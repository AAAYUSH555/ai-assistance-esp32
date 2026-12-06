import argparse
import json
import os
import sys
import zipfile
from pathlib import Path
from typing import Optional

# Switch to the project root directory.
os.chdir(Path(__file__).resolve().parent.parent)

################################################################################
# Common utility functions
################################################################################

def _get_compile_define(name: str) -> Optional[str]:
    """Return a -D<name>="..." value from build/compile_commands.json."""
    compile_file = Path("build/compile_commands.json")
    if not compile_file.exists():
        return None
    with compile_file.open() as f:
        data = json.load(f)
    marker = f"-D{name}=\\\""
    for item in data:
        if not item["file"].endswith("main.cc"):
            continue
        cmd = item["command"]
        if marker in cmd:
            return cmd.split(marker)[1].split("\\\"")[0].strip()
    return None


def get_board_type_from_compile_commands() -> Optional[str]:
    """Parse the current compiled BOARD_TYPE from build/compile_commands.json."""
    return _get_compile_define("BOARD_TYPE")


def get_board_name_from_compile_commands() -> Optional[str]:
    """Parse the current variant's BOARD_NAME from build/compile_commands.json."""
    return _get_compile_define("BOARD_NAME")


def get_project_version() -> Optional[str]:
    """Read set(PROJECT_VER "x.y.z") from the root CMakeLists.txt."""
    with Path("CMakeLists.txt").open() as f:
        for line in f:
            if line.startswith("set(PROJECT_VER"):
                return line.split("\"")[1]
    return None


def merge_bin() -> None:
    if os.system("idf.py merge-bin") != 0:
        print("merge-bin failed", file=sys.stderr)
        sys.exit(1)


def _zip_image_name(name: str) -> str:
    """Return the public filename for the merged image inside a release ZIP."""
    if name.endswith("-128x32"):
        return "ai-assistance-128x32.bin"
    return "ai-assistance-128x64.bin"


def _install_text(name: str, version: str, image_name: str) -> str:
    """Self-contained flashing instructions for a release ZIP."""
    return f"""AI Assistance {version}
Variant: {name}

The merged image in this archive is:
  {image_name}

Flash it at offset 0x0:
  esptool.py --chip esp32 --port COM4 --baud 921600 \\
    write_flash --flash_mode dio --flash_freq 40m --flash_size 4MB \\
    0x0 {image_name}

This writes the bootloader, partition table, application, and wake-word
assets. It erases NVS, saved Wi-Fi networks, and any activation state.

Browser installer:
  https://aaayush555.github.io/ai-assistance-esp32/flasher/

License:
  LICENSE                    MIT for the upstream project and this fork
  THIRD_PARTY_NOTICES.md     component, font, and model notices
  licenses/                  full third-party license texts

README.md is the repository README. Links to docs/ and the hosted installer
refer to the GitHub repository; the image to flash in this archive is the file
named above.

The "Hi ESP" wake word is experimental on the classic ESP32. Read the
hardware test plan in docs/WAKE_WORD.md in the repository before relying on
it. If initialization fails, the device stays in button-to-talk mode.
"""


def _zip_members(version: str, image_name: str) -> list[tuple[Path, str]]:
    """Return (source, archive name) pairs for a release ZIP.

    A release ZIP must be self-contained from a licensing point of view: keep
    the MIT license, the third-party notices, and every full license text next
    to the merged image.
    """
    members: list[tuple[Path, str]] = [
        (Path("build/merged-binary.bin"), image_name),
        (Path("README.md"), "README.md"),
        (Path("LICENSE"), "LICENSE"),
        (Path("THIRD_PARTY_NOTICES.md"), "THIRD_PARTY_NOTICES.md"),
    ]

    release_notes = Path(f"docs/RELEASE_NOTES_v{version}.md")
    if release_notes.exists():
        members.append((release_notes, "RELEASE_NOTES.md"))

    license_dir = Path("licenses")
    if not license_dir.is_dir():
        raise FileNotFoundError("licenses/ directory is missing")
    for license_file in sorted(license_dir.iterdir()):
        if license_file.is_file():
            members.append((license_file, f"licenses/{license_file.name}"))

    for source, _ in members:
        if not source.exists():
            raise FileNotFoundError(f"release file is missing: {source}")

    return members


def zip_bin(name: str, version: str) -> None:
    """Zip the merged image plus license files to releases/v{version}_{name}.zip."""
    out_dir = Path("releases")
    out_dir.mkdir(exist_ok=True)
    output_path = out_dir / f"v{version}_{name}.zip"

    if output_path.exists():
        output_path.unlink()

    image_name = _zip_image_name(name)
    with zipfile.ZipFile(output_path, "w", compression=zipfile.ZIP_DEFLATED) as zipf:
        zipf.writestr("INSTALL.txt", _install_text(name, version, image_name))
        for source, archive_name in _zip_members(version, image_name):
            zipf.write(source, arcname=archive_name)

    print(f"Wrote {output_path} ({output_path.stat().st_size} bytes)")

################################################################################
# Board / variant related functions
################################################################################

_BOARDS_DIR = Path("main/boards")


def _collect_variants(config_filename: str = "config.json") -> list[dict[str, str]]:
    """Traverse all boards under main/boards and collect variant information.

    Return example:
        [{"board": "bread-compact-ml307", "name": "bread-compact-ml307"}, ...]
    """
    variants: list[dict[str, str]] = []
    for board_path in _BOARDS_DIR.iterdir():
        if not board_path.is_dir():
            continue
        if board_path.name == "common":
            continue
        cfg_path = board_path / config_filename
        if not cfg_path.exists():
            print(f"[WARN] {cfg_path} does not exist, skipping", file=sys.stderr)
            continue
        try:
            with cfg_path.open() as f:
                cfg = json.load(f)
            for build in cfg.get("builds", []):
                variants.append({"board": board_path.name, "name": build["name"]})
        except Exception as e:
            print(f"[ERROR] could not parse {cfg_path}: {e}", file=sys.stderr)
    return variants


def _parse_board_config_map() -> dict[str, str]:
    """Build the mapping of CONFIG_BOARD_TYPE_xxx and board_type from main/CMakeLists.txt."""
    cmake_file = Path("main/CMakeLists.txt")
    mapping: dict[str, str] = {}
    lines = cmake_file.read_text(encoding="utf-8").splitlines()
    for idx, line in enumerate(lines):
        if "if(CONFIG_BOARD_TYPE_" in line:
            config_name = line.strip().split("if(")[1].split(")")[0]
            if idx + 1 < len(lines):
                next_line = lines[idx + 1].strip()
                if next_line.startswith("set(BOARD_TYPE"):
                    board_type = next_line.split('"')[1]
                    mapping[config_name] = board_type
    return mapping


def _find_board_config(board_type: str) -> Optional[str]:
    """Find the corresponding CONFIG_BOARD_TYPE_xxx for the given board_type."""
    for config, b_type in _parse_board_config_map().items():
        if b_type == board_type:
            return config
    return None

################################################################################
# Check board_type in CMakeLists
################################################################################

def _board_type_exists(board_type: str) -> bool:
    cmake_file = Path("main/CMakeLists.txt")
    pattern = f'set(BOARD_TYPE "{board_type}")'
    return pattern in cmake_file.read_text(encoding="utf-8")

################################################################################
# Compile implementation
################################################################################

def release(board_type: str, config_filename: str = "config.json", *, filter_name: Optional[str] = None) -> None:
    """Compile and package all or one variant of the specified board_type.

    Args:
        board_type: directory name under main/boards
        config_filename: config.json name (default: config.json)
        filter_name: if specified, only build the matching build["name"]
    """
    cfg_path = _BOARDS_DIR / board_type / config_filename
    if not cfg_path.exists():
        print(f"[WARN] {cfg_path} does not exist; cannot build {board_type}")
        return

    project_version = get_project_version()
    print(f"Project version: {project_version} ({cfg_path})")

    with cfg_path.open() as f:
        cfg = json.load(f)
    target = cfg["target"]

    builds = cfg.get("builds", [])
    if filter_name:
        builds = [b for b in builds if b["name"] == filter_name]
        if not builds:
            print(
                f"[ERROR] {board_type} {config_filename} has no build named {filter_name}",
                file=sys.stderr,
            )
            sys.exit(1)

    for build in builds:
        name = build["name"]
        if not name.startswith(board_type):
            raise ValueError(f"build.name {name} must start with {board_type}")

        # Rebuild every time: an existing ZIP may be from an older source tree,
        # and silently skipping it is a common way to ship a stale installer.
        # zip_bin() replaces the file, so a rebuild is always safe.

        # Process sdkconfig_append.
        board_type_config = _find_board_config(board_type)
        sdkconfig_append = [f"{board_type_config}=y"]
        sdkconfig_append.extend(build.get("sdkconfig_append", []))

        print("-" * 80)
        print(f"name: {name}")
        print(f"target: {target}")
        for item in sdkconfig_append:
            print(f"sdkconfig_append: {item}")

        os.environ.pop("IDF_TARGET", None)

        # Call set-target.
        if os.system(f"idf.py set-target {target}") != 0:
            print("set-target failed", file=sys.stderr)
            sys.exit(1)

        # Append sdkconfig.
        with Path("sdkconfig").open("a") as f:
            f.write("\n")
            f.write("# Append by release.py\n")
            for append in sdkconfig_append:
                f.write(f"{append}\n")

        # Build with the BOARD_NAME macro set to the variant name.
        if os.system(f"idf.py -DBOARD_NAME={name} -DBOARD_TYPE={board_type} build") != 0:
            print("build failed", file=sys.stderr)
            sys.exit(1)

        merge_bin()
        zip_bin(name, project_version)

################################################################################
# CLI entry
################################################################################

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "board",
        nargs="?",
        default=None,
        help="Board directory to build, or 'all'",
    )
    parser.add_argument(
        "-c",
        "--config",
        default="config.json",
        help="Board config filename (default: config.json)",
    )
    parser.add_argument(
        "--list-boards",
        action="store_true",
        help="List boards and variants without building",
    )
    parser.add_argument(
        "--json",
        action="store_true",
        help="With --list-boards, print JSON instead of plain text",
    )
    parser.add_argument(
        "--name",
        help="Only build the named variant of the selected board",
    )

    args = parser.parse_args()

    # List mode.
    if args.list_boards:
        variants = _collect_variants(config_filename=args.config)
        if args.json:
            print(json.dumps(variants))
        else:
            for v in variants:
                print(f"{v['board']}: {v['name']}")
        sys.exit(0)

    # Package the firmware that is already built in the current directory.
    if args.board is None:
        merge_bin()
        curr_board_type = get_board_type_from_compile_commands()
        if curr_board_type is None:
            print(
                "Could not determine board_type from build/compile_commands.json",
                file=sys.stderr,
            )
            sys.exit(1)
        project_ver = get_project_version()
        # BOARD_NAME distinguishes the 128x32 variant from the 128x64 one.
        # Without it a package-only run would overwrite the 128x64 ZIP with a
        # 128x32 image.
        package_name = get_board_name_from_compile_commands() or curr_board_type
        zip_bin(package_name, project_ver)
        sys.exit(0)

    # Compile mode.
    board_type_input: str = args.board
    name_filter: Optional[str] = args.name

    # Check board_type in CMakeLists.
    if board_type_input != "all" and not _board_type_exists(board_type_input):
        print(
            f"[ERROR] main/CMakeLists.txt does not define board_type {board_type_input}",
            file=sys.stderr,
        )
        sys.exit(1)

    variants_all = _collect_variants(config_filename=args.config)

    # Filter the board_type list.
    target_board_types: set[str]
    if board_type_input == "all":
        target_board_types = {v["board"] for v in variants_all}
    else:
        target_board_types = {board_type_input}

    for bt in sorted(target_board_types):
        if not _board_type_exists(bt):
            print(
                f"[ERROR] main/CMakeLists.txt does not define board_type {bt}",
                file=sys.stderr,
            )
            sys.exit(1)
        cfg_path = _BOARDS_DIR / bt / args.config
        if bt == board_type_input and not cfg_path.exists():
            print(f"[WARN] {bt} has no {args.config}; skipping")
            sys.exit(0)
        release(
            bt,
            config_filename=args.config,
            filter_name=name_filter if bt == board_type_input else None,
        )
