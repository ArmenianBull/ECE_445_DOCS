from gpiozero import Button
import time
import os
import cv2
import numpy as np

os.system("v4l2-ctl -d /dev/video0 --set-ctrl=brightness=50")
os.system("v4l2-ctl -d /dev/video0 --set-ctrl=backlight_compensation=2")


PIN_TRIGGER     = 27
NUM_PHOTOS      = 150

ALBUM           = "/home/raspberry/webcam_pics"
PANORAMA_DIR    = "/home/raspberry/panoramas"

CENTER          = (306, 220)
RADIUS_OUTER    = 75
RADIUS_INNER    = 63
OUTPUT_HEIGHT   = 4000
ANGULAR_RES     = 500
NONLINEAR       = True


BLEND_PX        = 200

TILE_HEIGHT_PX  = 30000

JPEG_MAX_DIM    = 65000


os.makedirs(ALBUM, exist_ok=True)
os.makedirs(PANORAMA_DIR, exist_ok=True)

def clear_album():
    for f in os.listdir(ALBUM):
        if f.startswith("image") and f.endswith(".jpg"):
            os.remove(os.path.join(ALBUM, f))

def next_filename():
    n = len([f for f in os.listdir(ALBUM) if f.startswith("image")])
    return os.path.join(ALBUM, f"image{n+1}.jpg")

def get_next_panorama_base():
    nums = []
    for f in os.listdir(PANORAMA_DIR):
        if f.startswith("tube"):
            stem = f[4:].split('_')[0].split('.')[0]
            try:
                nums.append(int(stem))
            except ValueError:
                pass
    idx = max(nums, default=0) + 1
    return os.path.join(PANORAMA_DIR, f"tube{idx}")


cap = cv2.VideoCapture(0)
cap.set(cv2.CAP_PROP_FRAME_WIDTH, 640)
cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 480)
cap.set(cv2.CAP_PROP_FPS, 30)
if not cap.isOpened():
    raise RuntimeError("Could not open /dev/video0")

def take_picture():
    fname = next_filename()
    ret, frame = cap.read()
    if not ret:
        print("ERROR: failed to capture frame")
        return None
    cv2.imwrite(fname, frame)
    return fname


def unwrap_cone_reflection(image_path, center, radius_outer, radius_inner,
                           output_height=400, angular_resolution=3600,
                           nonlinear=False):
    img = cv2.imread(image_path)
    if img is None:
        raise FileNotFoundError(f"Could not load image: {image_path}")
    unwrapped = cv2.warpPolar(
        img, (angular_resolution, output_height),
        center, radius_outer,
        flags=cv2.WARP_POLAR_LINEAR + cv2.WARP_FILL_OUTLIERS
    )
    unwrapped = cv2.rotate(unwrapped, cv2.ROTATE_90_CLOCKWISE)
    if radius_inner > 0:
        frac_inner = radius_inner / radius_outer
        start_row = int(frac_inner * unwrapped.shape[0])
        unwrapped = unwrapped[start_row:, :]
    if nonlinear:
        h, w = unwrapped.shape[:2]
        y = np.linspace(radius_inner, radius_outer, h, dtype=np.float32)
        y = (y - radius_inner) / (radius_outer - radius_inner)
        theta = 2 * (np.pi/4 - np.arctan(y))
        theta_norm = theta / np.max(theta)
        y_mapped = (theta_norm * (h - 1)).astype(np.float32)
        map_y = np.tile(y_mapped[:, np.newaxis], (1, w))
        map_x = np.tile(np.arange(w, dtype=np.float32)[np.newaxis, :], (h, 1))
        unwrapped = cv2.remap(unwrapped, map_x, map_y, interpolation=cv2.INTER_LINEAR)
        unwrapped = cv2.flip(unwrapped, -1)
    return unwrapped


def streaming_stitch(image_paths, output_base):
    first = unwrap_cone_reflection(
        image_paths[0], CENTER, RADIUS_OUTER,
        radius_inner=RADIUS_INNER,
        output_height=OUTPUT_HEIGHT,
        angular_resolution=ANGULAR_RES,
        nonlinear=NONLINEAR
    )
    strip_h, strip_w = first.shape[:2]
    blend = min(BLEND_PX, strip_h // 2)
    stride = strip_h - blend
    n = len(image_paths)
    total_h = strip_h + (n - 1) * stride

    raw_mb = total_h * strip_w * 3 / 1e6
    print(f"\nPanorama: {total_h} x {strip_w} px  ({raw_mb:.0f} MB raw on disk)")
    print(f"Strip {strip_h} px, blend overlap {blend} px, stride {stride} px")

    raw_path = output_base + ".raw.npy"
    pano = np.lib.format.open_memmap(
        raw_path, mode='w+', dtype=np.uint8, shape=(total_h, strip_w, 3)
    )

    pano[:strip_h] = first
    del first

    if blend > 0:
        alpha = np.linspace(0.0, 1.0, blend, dtype=np.float32)[:, None, None]

    for i in range(1, n):
        print(f"  unwrap+blend {i+1}/{n}: {image_paths[i]}")
        new_strip = unwrap_cone_reflection(
            image_paths[i], CENTER, RADIUS_OUTER,
            radius_inner=RADIUS_INNER,
            output_height=OUTPUT_HEIGHT,
            angular_resolution=ANGULAR_RES,
            nonlinear=NONLINEAR
        )
        y0 = i * stride
        if blend > 0:
            existing = pano[y0:y0 + blend].astype(np.float32)
            incoming = new_strip[:blend].astype(np.float32)
            mixed = (1 - alpha) * existing + alpha * incoming
            pano[y0:y0 + blend] = np.clip(mixed, 0, 255).astype(np.uint8)
            pano[y0 + blend:y0 + strip_h] = new_strip[blend:]
        else:
            pano[y0:y0 + strip_h] = new_strip
        del new_strip

    pano.flush()

    saved = []
    if total_h <= JPEG_MAX_DIM:
        path = output_base + ".jpg"
        print(f"\nSaving single JPEG: {path}")
        cv2.imwrite(path, np.array(pano), [cv2.IMWRITE_JPEG_QUALITY, 92])
        saved.append(path)
    else:
        print(f"\nPanorama exceeds {JPEG_MAX_DIM}px JPEG limit — saving as tiles...")
        n_tiles = (total_h + TILE_HEIGHT_PX - 1) // TILE_HEIGHT_PX
        for t in range(n_tiles):
            y_start = t * TILE_HEIGHT_PX
            y_end   = min(y_start + TILE_HEIGHT_PX, total_h)
            tile_path = f"{output_base}_part{t+1:02d}.jpg"
            tile = np.array(pano[y_start:y_end])
            cv2.imwrite(tile_path, tile, [cv2.IMWRITE_JPEG_QUALITY, 92])
            saved.append(tile_path)
            print(f"  {tile_path}  ({y_end - y_start} rows)")
            del tile

    del pano
    os.remove(raw_path)  
    return saved


captured_images = []
capture_count   = 0
session_active  = False

trigger = Button(PIN_TRIGGER, pull_up=False, bounce_time=0.002)

def trigger_callback():
    global capture_count, session_active
    if not session_active or capture_count >= NUM_PHOTOS:
        return
    print(f"trigger {capture_count + 1}/{NUM_PHOTOS}")
    fname = take_picture()
    if fname:
        captured_images.append(fname)
        capture_count += 1
    if capture_count >= NUM_PHOTOS:
        session_active = False
        print("Photo session complete.")

trigger.when_pressed = trigger_callback


try:
    while True:
        clear_album()
        captured_images.clear()
        capture_count = 0
        input("Press Enter when ready to start the session...")
        session_active = True
        print("Listening for triggers from STM32...")
        while session_active:
            time.sleep(0.02)

        output_base = get_next_panorama_base()
        saved = streaming_stitch(captured_images, output_base)
        print(f"\nDONE! {len(saved)} file(s) written:")
        for p in saved:
            print(f"  {p}")
        print()

except KeyboardInterrupt:
    print("\nExiting...")
finally:
    cap.release()