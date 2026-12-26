#!/usr/bin/env python3
"""Developer reference build for comparing the earlier US V1.006 player.

For native play, use the packaged launcher or tools/native_game.py. This
legacy tool is separate from the one-time setup shipped in native releases.

Lets a player pick their own Mortal Kombat Gold (US V1.006, T-9701N) `.chd`, `.gdi`, or
extracted tracks folder, build/update `OpenMKGold` outside the Git checkout via
`tools/build_gold.py`, configure HD scale, MSAA, 16:9 widescreen, texture packs, 1P/2P
controls, and launch offline or 2P online rollback netplay matches without using CLI flags.

Uses only the Python standard library (`tkinter`).
"""

from __future__ import annotations

from dataclasses import dataclass
import os
from pathlib import Path
import subprocess
import sys
import threading

ROOT = Path(__file__).resolve().parents[1]
BUILD_TOOL = ROOT / "tools" / "build_gold.py"


@dataclass
class LaunchConfig:
    install_dir: Path
    disc_path: Path | None = None
    scale: int = 2
    msaa: int = 4
    wide: bool = True
    fullscreen: bool = False
    vsync: bool = True
    mute: bool = False
    controls_2p: bool = False
    textures_dir: Path | None = None
    dump_textures_dir: Path | None = None
    net_mode: str = "offline"   # "offline" | "host" | "join"
    net_host_port: int = 7845
    net_join_addr: str = "127.0.0.1:7845"
    net_delay: int = 2
    net_rollback: int = 8
    two_gamepads: bool = False   # when controls_2p is enabled, pad 1 also controls P1


def find_player_executable(install_dir: Path) -> Path | None:
    for name in ("OpenMKGold.exe", "OpenMKGold", "kr_play.exe", "kr_play"):
        cand = install_dir / name
        if cand.is_file():
            return cand
    return None


def build_options_text(cfg: LaunchConfig) -> str:
    # The local files only route controllers. Keep the game's buttons and dead zone.
    # Online play sends port A from each PC, even when this PC joins as player 2.
    lines = [
        "# OpenMKGold launcher options (managed by tools/gold_launcher.py)",
        "--bindings controls.txt",
    ]
    if cfg.net_mode == "offline" and cfg.controls_2p:
        lines.append("--bindings controls-2pads.txt" if cfg.two_gamepads else "--bindings controls-2p.txt")
    lines.extend([
        "--memory saves",
        "--states states",
        f"--scale {cfg.scale}",
    ])
    if cfg.msaa in (2, 4, 8):
        lines.append(f"--msaa {cfg.msaa}")
    if cfg.wide:
        lines.append("--wide")
    if cfg.fullscreen:
        lines.append("--fullscreen")
    if not cfg.vsync:
        lines.append("--no-vsync")
    if cfg.mute:
        lines.append("--mute")
    if cfg.textures_dir:
        lines.append(f"--textures {cfg.textures_dir}")
    if cfg.dump_textures_dir:
        lines.append(f"--dump-textures {cfg.dump_textures_dir}")
    return "\n".join(lines) + "\n"


def build_launch_command(cfg: LaunchConfig, exe: Path | None = None) -> list[str]:
    binary = exe or find_player_executable(cfg.install_dir)
    if binary is None:
        raise FileNotFoundError(f"OpenMKGold binary not found in {cfg.install_dir}")
    cmd = [str(binary)]
    if cfg.disc_path is not None:
        cmd.append(str(cfg.disc_path))
    if cfg.net_mode == "host":
        cmd.extend([
            "--host", str(cfg.net_host_port),
            "--input-delay", str(cfg.net_delay),
            "--rollback", str(cfg.net_rollback),
        ])
    elif cfg.net_mode == "join":
        cmd.extend([
            "--join", cfg.net_join_addr.strip(),
            "--rollback", str(cfg.net_rollback),
        ])
    return cmd


def save_launcher_files(cfg: LaunchConfig) -> None:
    cfg.install_dir.mkdir(parents=True, exist_ok=True)
    (cfg.install_dir / "options.txt").write_text(build_options_text(cfg), encoding="utf-8")
    if cfg.disc_path is not None:
        (cfg.install_dir / "disc.txt").write_text(str(cfg.disc_path.resolve()) + "\n", encoding="utf-8")


def run_gui() -> int:
    try:
        import tkinter as tk
        from tkinter import filedialog, messagebox, ttk
    except ImportError as exc:
        print(f"tkinter is required for the GUI launcher: {exc}", file=sys.stderr)
        return 1

    root = tk.Tk()
    root.title("OpenMKGold — Developer reference build (US V1.006)")
    root.minsize(680, 560)

    default_out = Path.home() / "OpenMKGold-dist"
    disc_var = tk.StringVar()
    out_var = tk.StringVar(value=str(default_out))
    scale_var = tk.IntVar(value=2)
    msaa_var = tk.IntVar(value=4)
    wide_var = tk.BooleanVar(value=True)
    fullscreen_var = tk.BooleanVar(value=False)
    vsync_var = tk.BooleanVar(value=True)
    mute_var = tk.BooleanVar(value=False)
    local_profiles = ("1P keyboard or pad", "2P keyboard + pad", "2P two gamepads")
    local_var = tk.StringVar(value=local_profiles[0])
    tex_var = tk.StringVar()
    dump_var = tk.StringVar()
    net_mode_var = tk.StringVar(value="offline")
    host_port_var = tk.StringVar(value="7845")
    join_addr_var = tk.StringVar(value="127.0.0.1:7845")
    delay_var = tk.StringVar(value="2")
    rollback_var = tk.StringVar(value="8")
    status_var = tk.StringVar(value="Select your Mortal Kombat Gold (US V1.006) .chd or .gdi image to begin.")

    frame = ttk.Frame(root, padding=14)
    frame.pack(fill="both", expand=True)

    def make_config() -> LaunchConfig:
        disc_s = disc_var.get().strip()
        tex_s = tex_var.get().strip()
        dump_s = dump_var.get().strip()
        return LaunchConfig(
            install_dir=Path(out_var.get().strip() or str(default_out)),
            disc_path=Path(disc_s) if disc_s else None,
            scale=int(scale_var.get()),
            msaa=int(msaa_var.get()),
            wide=bool(wide_var.get()),
            fullscreen=bool(fullscreen_var.get()),
            vsync=bool(vsync_var.get()),
            mute=bool(mute_var.get()),
            controls_2p=local_var.get() != local_profiles[0],
            two_gamepads=local_var.get() == local_profiles[2],
            textures_dir=Path(tex_s) if tex_s else None,
            dump_textures_dir=Path(dump_s) if dump_s else None,
            net_mode=net_mode_var.get(),
            net_host_port=int(host_port_var.get() or "7845"),
            net_join_addr=join_addr_var.get().strip() or "127.0.0.1:7845",
            net_delay=int(delay_var.get() or "2"),
            net_rollback=int(rollback_var.get() or "8"),
        )

    def browse_disc():
        path = filedialog.askopenfilename(
            title="Select Mortal Kombat Gold (US V1.006) Disc Image",
            filetypes=[("Dreamcast Disc Images", "*.chd *.gdi"), ("All Files", "*.*")],
        )
        if path:
            disc_var.set(path)

    def browse_dir(var: tk.StringVar, title: str):
        path = filedialog.askdirectory(title=title)
        if path:
            var.set(path)

    # Disc & Install Folder
    sec_files = ttk.LabelFrame(frame, text="Disc Image & Build Folder (US V1.006 / Redump Rev 1)", padding=10)
    sec_files.pack(fill="x", pady=(0, 10))
    ttk.Label(sec_files, text="Disc (.chd / .gdi):").grid(row=0, column=0, sticky="w")
    ttk.Entry(sec_files, textvariable=disc_var, width=54).grid(row=0, column=1, padx=6, sticky="ew")
    ttk.Button(sec_files, text="Browse...", command=browse_disc).grid(row=0, column=2)
    ttk.Label(sec_files, text="Install Folder:").grid(row=1, column=0, sticky="w", pady=(6, 0))
    ttk.Entry(sec_files, textvariable=out_var, width=54).grid(row=1, column=1, padx=6, pady=(6, 0), sticky="ew")
    ttk.Button(sec_files, text="Browse...", command=lambda: browse_dir(out_var, "Select Install Folder")).grid(
        row=1, column=2, pady=(6, 0)
    )
    sec_files.columnconfigure(1, weight=1)

    # Graphics
    sec_gfx = ttk.LabelFrame(frame, text="Graphics, Texture Packs & Controls", padding=10)
    sec_gfx.pack(fill="x", pady=(0, 10))
    ttk.Label(sec_gfx, text="HD Scale:").grid(row=0, column=0, sticky="w")
    ttk.Combobox(sec_gfx, textvariable=scale_var, values=(1, 2, 3, 4), width=6, state="readonly").grid(
        row=0, column=1, sticky="w", padx=6
    )
    ttk.Label(sec_gfx, text="MSAA:").grid(row=0, column=2, sticky="w", padx=(12, 0))
    ttk.Combobox(sec_gfx, textvariable=msaa_var, values=(0, 2, 4, 8), width=6, state="readonly").grid(
        row=0, column=3, sticky="w", padx=6
    )
    ttk.Checkbutton(sec_gfx, text="16:9 Widescreen", variable=wide_var).grid(row=0, column=4, padx=10, sticky="w")
    ttk.Checkbutton(sec_gfx, text="Fullscreen", variable=fullscreen_var).grid(row=0, column=5, sticky="w")
    ttk.Checkbutton(sec_gfx, text="VSync", variable=vsync_var).grid(row=1, column=0, columnspan=2, sticky="w", pady=(6, 0))
    ttk.Checkbutton(sec_gfx, text="Mute Audio", variable=mute_var).grid(row=1, column=2, columnspan=2, sticky="w", pady=(6, 0))
    local = ttk.Frame(sec_gfx)
    local.grid(row=1, column=4, columnspan=2, sticky="w", pady=(6, 0))
    ttk.Label(local, text="Offline controls").pack(side="left", padx=(0, 6))
    profile = ttk.Combobox(local, textvariable=local_var, values=local_profiles, width=19, state="readonly")
    profile.pack(side="left")

    def update_profile_state(*_):
        profile.configure(state="readonly" if net_mode_var.get() == "offline" else "disabled")

    net_mode_var.trace_add("write", update_profile_state)
    ttk.Label(sec_gfx, text="Texture Pack:").grid(row=2, column=0, sticky="w", pady=(6, 0))
    ttk.Entry(sec_gfx, textvariable=tex_var).grid(row=2, column=1, columnspan=4, sticky="ew", padx=6, pady=(6, 0))
    ttk.Button(sec_gfx, text="Browse...", command=lambda: browse_dir(tex_var, "Select Texture Pack Folder")).grid(
        row=2, column=5, pady=(6, 0)
    )
    ttk.Label(sec_gfx, text="Dump Textures:").grid(row=3, column=0, sticky="w", pady=(6, 0))
    ttk.Entry(sec_gfx, textvariable=dump_var).grid(row=3, column=1, columnspan=4, sticky="ew", padx=6, pady=(6, 0))
    ttk.Button(sec_gfx, text="Browse...", command=lambda: browse_dir(dump_var, "Select Texture Dump Folder")).grid(
        row=3, column=5, pady=(6, 0)
    )
    sec_gfx.columnconfigure(4, weight=1)

    # Online Rollback
    sec_net = ttk.LabelFrame(frame, text="2P Online Rollback Netplay (UDP)", padding=10)
    sec_net.pack(fill="x", pady=(0, 10))
    ttk.Radiobutton(sec_net, text="Offline", variable=net_mode_var, value="offline").grid(row=0, column=0, sticky="w")
    ttk.Radiobutton(sec_net, text="Host 2P", variable=net_mode_var, value="host").grid(row=0, column=1, sticky="w", padx=8)
    ttk.Radiobutton(sec_net, text="Join 2P", variable=net_mode_var, value="join").grid(row=0, column=2, sticky="w", padx=8)
    ttk.Label(sec_net, text="Host Port:").grid(row=1, column=0, sticky="w", pady=(6, 0))
    ttk.Entry(sec_net, textvariable=host_port_var, width=10).grid(row=1, column=1, sticky="w", padx=6, pady=(6, 0))
    ttk.Label(sec_net, text="Join Host:Port:").grid(row=1, column=2, sticky="w", pady=(6, 0))
    ttk.Entry(sec_net, textvariable=join_addr_var, width=22).grid(row=1, column=3, sticky="ew", padx=6, pady=(6, 0))
    ttk.Label(sec_net, text="Input Delay:").grid(row=2, column=0, sticky="w", pady=(6, 0))
    ttk.Entry(sec_net, textvariable=delay_var, width=8).grid(row=2, column=1, sticky="w", padx=6, pady=(6, 0))
    ttk.Label(sec_net, text="Rollback Frames:").grid(row=2, column=2, sticky="w", pady=(6, 0))
    ttk.Entry(sec_net, textvariable=rollback_var, width=8).grid(row=2, column=3, sticky="w", padx=6, pady=(6, 0))
    sec_net.columnconfigure(3, weight=1)

    # Actions
    btns = ttk.Frame(frame)
    btns.pack(fill="x", pady=(4, 8))

    def on_build():
        cfg = make_config()
        if cfg.disc_path is None or not cfg.disc_path.exists():
            messagebox.showerror("OpenMKGold", "Choose your Mortal Kombat Gold (US V1.006) .chd or .gdi image first.")
            return
        cmd = [
            sys.executable, "-B", str(BUILD_TOOL), str(cfg.disc_path),
            "--out", str(cfg.install_dir), "--scale", str(cfg.scale), "--msaa", str(cfg.msaa),
        ]
        if cfg.wide:
            cmd.append("--wide")
        status_var.set("Building OpenMKGold (this takes ~1 minute)...")

        def worker():
            res = subprocess.run(cmd, capture_output=True, text=True)
            if res.returncode == 0:
                save_launcher_files(cfg)
                root.after(0, lambda: status_var.set(f"Build succeeded! Ready in {cfg.install_dir}"))
            else:
                tail = (res.stderr or res.stdout)[-400:]
                root.after(0, lambda: (status_var.set("Build failed."), messagebox.showerror("Build Failed", tail)))

        threading.Thread(target=worker, daemon=True).start()

    def on_launch():
        cfg = make_config()
        exe = find_player_executable(cfg.install_dir)
        if exe is None:
            messagebox.showerror("OpenMKGold", f"No OpenMKGold binary in {cfg.install_dir}. Click Build first.")
            return
        save_launcher_files(cfg)
        cmd = build_launch_command(cfg, exe)
        status_var.set(f"Launching: {' '.join(cmd)}")
        subprocess.Popen(cmd, cwd=str(cfg.install_dir))

    ttk.Button(btns, text="Build reference player", command=on_build).pack(side="left", padx=(0, 8))
    ttk.Button(btns, text="Launch reference player", command=on_launch).pack(side="left")

    ttk.Label(frame, textvariable=status_var, relief="sunken", anchor="w", padding=6).pack(fill="x", side="bottom")
    root.mainloop()
    return 0


if __name__ == "__main__":
    sys.exit(run_gui())
