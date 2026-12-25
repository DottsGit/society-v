"""
Society V - Generates seamless 1024x1024 Gerstner-style ocean wave normal & sunlit wave-crest shimmer maps (.venv numpy+PIL).
Makes animated Coast & Ocean water unmistakably read as living seawater from Civ V strategy camera altitude!
"""
import os
import numpy as np
from PIL import Image

OUT_DIR = r"G:\Game Development\Projects\society-v\Art\Textures"
os.makedirs(OUT_DIR, exist_ok=True)


def generate_tileable_waves(size=1024):
    u = np.linspace(0.0, 2.0 * np.pi, size, endpoint=False, dtype=np.float32)
    v = np.linspace(0.0, 2.0 * np.pi, size, endpoint=False, dtype=np.float32)
    X, Y = np.meshgrid(u, v)

    # Multi-directional Gerstner-like wave train (strictly integer frequencies -> 100% seamless tile!)
    waves = [
        # (kx, ky, amp, phase, steepness)
        ( 3.0,  2.0, 0.34, 0.4, 1.55),
        (-2.0,  4.0, 0.28, 1.9, 1.45),
        ( 5.0, -3.0, 0.22, 3.1, 1.60),
        ( 1.0,  6.0, 0.18, 0.8, 1.35),
        (-6.0, -2.0, 0.15, 2.4, 1.50),
        ( 8.0,  5.0, 0.11, 4.2, 1.40),
        (-5.0,  9.0, 0.09, 1.1, 1.35),
        (11.0, -7.0, 0.07, 5.0, 1.30),
        (-9.0, -11.0, 0.06, 2.8, 1.25),
        (14.0,  10.0, 0.045, 0.5, 1.20),
        (-13.0, 15.0, 0.035, 3.7, 1.20),
    ]

    H = np.zeros((size, size), dtype=np.float32)
    dHdX = np.zeros((size, size), dtype=np.float32)
    dHdY = np.zeros((size, size), dtype=np.float32)

    for (kx, ky, amp, ph, steep) in waves:
        arg = kx * X + ky * Y + ph
        s = np.sin(arg)
        c = np.cos(arg)
        # Sharpened wave crests (trochoidal/Gerstner profile: broad troughs, crisp ridges!)
        base = 0.5 * (s + 1.0)
        h_w = amp * (base ** steep)
        dh_darg = amp * steep * (base ** (steep - 1.0)) * 0.5 * c
        H += h_w
        dHdX += dh_darg * kx
        dHdY += dh_darg * ky

    # Normalize height to [0, 1]
    H_norm = (H - H.min()) / max(1e-6, (H.max() - H.min()))

    # Build crisp tangent-space normal map
    strength = 1.65
    nx = -dHdX * strength
    ny = -dHdY * strength
    nz = np.ones_like(nx)
    inv_len = 1.0 / np.sqrt(nx * nx + ny * ny + nz * nz)
    nx *= inv_len
    ny *= inv_len
    nz *= inv_len

    n_rgb = np.stack([
        np.clip((nx * 0.5 + 0.5) * 255.0, 0, 255),
        np.clip((ny * 0.5 + 0.5) * 255.0, 0, 255),
        np.clip((nz * 0.5 + 0.5) * 255.0, 0, 255),
    ], axis=-1).astype(np.uint8)

    n_path = os.path.join(OUT_DIR, "T_Water_Waves_N.png")
    Image.fromarray(n_rgb, mode="RGB").save(n_path)

    # Wave-crest mask: soft wave body in R, sharp bright wavelet crest lines in G, trough depth in B
    crest_sharp = np.clip((H_norm - 0.52) / 0.48, 0.0, 1.0) ** 2.2
    crest_soft  = np.clip((H_norm - 0.30) / 0.70, 0.0, 1.0)
    c_rgb = np.stack([
        np.clip(H_norm * 255.0, 0, 255),
        np.clip(crest_sharp * 255.0, 0, 255),
        np.clip(crest_soft * 255.0, 0, 255),
    ], axis=-1).astype(np.uint8)
    c_path = os.path.join(OUT_DIR, "T_Water_Waves_Crest.png")
    Image.fromarray(c_rgb, mode="RGB").save(c_path)
    print(f"Saved seamless Gerstner wave maps: {n_path}, {c_path}")


if __name__ == "__main__":
    generate_tileable_waves(1024)
