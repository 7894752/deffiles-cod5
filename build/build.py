"""Compile and link the Call of Duty: World at War converter DLLs.

Every module is described by build/sources/<module>.json: compile flag sets, translation units, include folders, link
flags and libraries. build/toolchains.json lists the SHA-256 of the compiler, linker and library files the originals
were built with. The script uses only the Python 3 standard library. It runs the compiler, librarian, linker and
manifest tool, and it never runs or loads the DLLs it builds.

Folders of the toolchains and SDKs come from command-line options, then from environment variables, then from an
optional build/paths.local.json (a JSON object with the same keys as the environment variables).
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
CREATE_NO_WINDOW = 0x08000000

# option name, environment variable, meaning
LOCATIONS = [
    ("vc71", "DEFFILES_VC71", "Vc7 folder of Visual C++ .NET 2003 (bin/, include/, lib/)"),
    ("sdk71", "DEFFILES_SDK71", "Platform SDK folder used with Visual C++ .NET 2003 (include/, lib/)"),
    ("vc8", "DEFFILES_VC8", "VC folder of Visual C++ 2005 SP1 (bin/, include/, lib/)"),
    ("sdk8", "DEFFILES_SDK8", "Platform SDK for Windows Server 2003 R2 folder (Include/, Lib/)"),
    ("dxsdk-dec2004", "DEFFILES_DXSDK_DEC2004", "DirectX 9.0c SDK (December 2004) folder with Include/"),
    ("dxsdk-aug2007", "DEFFILES_DXSDK_AUG2007", "DirectX SDK (August 2007) folder with Include/"),
    ("nvdds", "DEFFILES_NVDDS", "LIBS folder of NVIDIA DDS Utilities 7.83.0629.1500 with inc/"),
    ("dxsdk-mar2008", "DEFFILES_DXSDK_MAR2008", "DirectX SDK (March 2008) folder with Include/ and Lib/x86/"),
    ("originals", "DEFFILES_ORIGINALS", "optional folder with the original DLLs, for a byte comparison"),
]
PLACEHOLDER = re.compile(r"\$\{([A-Z0-9_]+)\}")
TOOLCHAIN_FOLDERS = {"vc71": ("DEFFILES_VC71", "DEFFILES_SDK71"), "vc8": ("DEFFILES_VC8", "DEFFILES_SDK8")}


def empty_folder(folder, root):
    """Delete a previous build of one module: only inside the output root, never through a junction."""
    import shutil
    folder, root = Path(folder).resolve(), Path(root).resolve()
    if folder == root or not folder.is_relative_to(root) or folder.name in ("", ".", ".."):
        raise SystemExit("Refusing to empty " + str(folder))
    if not folder.exists():
        return
    for path in folder.rglob("*"):
        if path.is_symlink() or (path.is_dir() and os.path.realpath(path) != str(path.resolve())):
            raise SystemExit("Refusing to empty a folder that contains links: " + str(path))
    shutil.rmtree(folder)


def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def inside(path, folder):
    path = Path(path).resolve()
    if not path.is_relative_to(folder.resolve()):
        raise SystemExit("Output path leaves the output folder: " + str(path))
    return path


class Locations:
    def __init__(self, args):
        local = HERE / "paths.local.json"
        stored = json.loads(local.read_text(encoding="utf-8")) if local.is_file() else {}
        self.values = {}
        for option, variable, _ in LOCATIONS:
            value = getattr(args, option.replace("-", "_")) or os.environ.get(variable) or stored.get(variable)
            if value:
                self.values[variable] = Path(value)

    def get(self, variable):
        if variable not in self.values:
            option = next(o for o, v, _ in LOCATIONS if v == variable)
            raise SystemExit("This module needs --%s (or the environment variable %s)" % (option, variable))
        return self.values[variable]

    def expand(self, text):
        return PLACEHOLDER.sub(lambda m: str(self.get("DEFFILES_" + m.group(1))).replace("\\", "/"), text)

    def folder(self, spelling):
        """A manifest folder: ${NAME}/... for an external folder, otherwise relative to the project root."""
        expanded = self.expand(spelling)
        return Path(expanded) if expanded != spelling else ROOT / spelling


class Toolchain:
    def __init__(self, name, locations, catalog):
        spec = catalog[name]
        root_variable, sdk_variable = TOOLCHAIN_FOLDERS[name]
        self.name = name
        self.root = locations.get(root_variable).resolve()
        self.sdk = locations.get(sdk_variable).resolve()
        for spelling, expected in spec["pinned_files"].items():
            base, relative = spelling.split("/", 1)
            path = ((self.root if base == "vc" else self.sdk) / relative).resolve()
            if not path.is_file():
                raise SystemExit("Missing toolchain file: " + str(path))
            if digest(path) != expected:
                raise SystemExit("Toolchain file differs from the one the originals were built with: " + str(path))
        self.cl = self.root / "bin/cl.exe"
        self.link = self.root / "bin/link.exe"
        self.lib = self.root / "bin/lib.exe"
        self.mt = self.root / "bin/mt.exe"
        env = dict(os.environ)
        for variable in ("CL", "_CL_", "LINK", "_LINK_", "INCLUDE", "LIB", "LIBPATH"):
            env.pop(variable, None)
        tools = [self.root / "bin", self.root.parent / "Common7/IDE", self.root.parent / "Common7/Tools"]
        env["PATH"] = os.pathsep.join(str(p) for p in tools if p.is_dir()) + os.pathsep + env.get("PATH", "")
        self.env = env


def run(command, cwd, env, log):
    log.parent.mkdir(parents=True, exist_ok=True)
    result = subprocess.run([str(x) for x in command], cwd=str(cwd), env=env, capture_output=True, timeout=900,
                            creationflags=CREATE_NO_WINDOW if os.name == "nt" else 0)
    output = (result.stdout + result.stderr).decode("mbcs" if os.name == "nt" else "utf-8", "replace")
    log.write_text(" ".join('"%s"' % x for x in command) + "\n\n" + output, encoding="utf-8")
    if result.returncode:
        raise SystemExit("Command failed (%d): %s\n%s" % (result.returncode, command[0], output[-8000:]))


def response_file(path, arguments):
    for value in arguments:
        if any(c in str(value) for c in '\r\n"'):
            raise SystemExit("Unsupported character in a response-file argument: " + str(value))
    path.write_text("\n".join('"%s"' % x for x in arguments) + "\n", encoding="ascii")


def stamp_fields(data):
    """Offsets and sizes of the link timestamps and the CodeView GUID/age of a 32-bit PE image."""
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        raise SystemExit("Not a PE image")
    sections_count, = struct.unpack_from("<H", data, pe + 6)
    optional_size, = struct.unpack_from("<H", data, pe + 20)
    optional = pe + 24
    if struct.unpack_from("<H", data, optional)[0] != 0x10B:
        raise SystemExit("Not a 32-bit PE image")
    directories = [struct.unpack_from("<II", data, optional + 96 + 8 * i) for i in range(16)]
    table = optional + optional_size
    sections = [struct.unpack_from("<IIII", data, table + 40 * i + 8) for i in range(sections_count)]

    def offset(rva):
        for virtual_size, address, raw_size, raw in sections:
            if address <= rva < address + max(virtual_size, raw_size):
                return raw + rva - address
        raise SystemExit("RVA outside the sections")

    fields = {"coff.timestamp": (pe + 8, 4)}
    if directories[0][0]:
        fields["export.timestamp"] = (offset(directories[0][0]) + 4, 4)
    if directories[6][0]:
        start = offset(directories[6][0])
        for i in range(directories[6][1] // 28):
            entry = start + 28 * i
            kind, size, _, raw = struct.unpack_from("<IIII", data, entry + 12)
            prefix = "debug.%d.type%d.size%d" % (i, kind, size)
            fields[prefix + ".timestamp"] = (entry + 4, 4)
            if kind == 2 and data[raw:raw + 4] == b"RSDS" and size >= 24:
                fields[prefix + ".rsds.guid"] = (raw + 4, 16)
                fields[prefix + ".rsds.age"] = (raw + 20, 4)
            elif kind == 2 and data[raw:raw + 4] == b"NB10" and size >= 16:
                fields[prefix + ".nb10.timestamp"] = (raw + 8, 4)
                fields[prefix + ".nb10.age"] = (raw + 12, 4)
    return fields


def apply_stamp(data, recorded):
    """Write the recorded link timestamps and debug GUID/age of the original into a fresh link output."""
    fields = stamp_fields(data)
    if set(fields) != set(recorded):
        raise SystemExit("The linked image has other stamp fields than the original: " +
                         ", ".join(sorted(set(fields) ^ set(recorded))))
    out = bytearray(data)
    for key, (position, size) in fields.items():
        value = bytes.fromhex(recorded[key])
        if len(value) != size:
            raise SystemExit("Recorded stamp field has the wrong size: " + key)
        out[position:position + size] = value
    return bytes(out)


def differing_bytes(a, b):
    return sum(x != y for x, y in zip(a, b)) + abs(len(a) - len(b))


def section_table(data):
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    count, = struct.unpack_from("<H", data, pe + 6)
    optional_size, = struct.unpack_from("<H", data, pe + 20)
    table = pe + 24 + optional_size
    result = [("headers", 0, 0, struct.unpack_from("<I", data, pe + 24 + 60)[0])]
    for i in range(count):
        name = data[table + 40 * i:table + 40 * i + 8].rstrip(b"\0").decode("ascii", "replace")
        virtual_size, rva, raw_size, raw = struct.unpack_from("<IIII", data, table + 40 * i + 8)
        result.append((name, rva, raw, raw_size if name != ".text" else virtual_size))
    return result


def section_report(original, candidate):
    """Per-section sizes and differing bytes of the stamped candidate against the original."""
    ours = {name: (rva, raw, size) for name, rva, raw, size in section_table(candidate)}
    for name, rva, raw, size in section_table(original):
        if name not in ours:
            print("  section %-8s missing in the build" % name)
            continue
        orva, oraw, osize = ours[name]
        a, b = original[raw:raw + size], candidate[oraw:oraw + osize]
        first = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), None)
        print("  section %-8s size %7d / build %7d  rva %06x/%06x  differing %6d  first at +0x%s" % (
            name, size, osize, rva, orva, differing_bytes(a, b), "%x" % first if first is not None else "-"))


def build(module, args, locations, catalog):
    manifest_path = HERE / "sources" / (module + ".json")
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    out_root = (args.out if args.out else ROOT / "build" / "out").resolve()
    out = (out_root / module).resolve()
    if args.only is None:
        empty_folder(out, out_root)
    out.mkdir(parents=True, exist_ok=True)
    toolchains = {}

    def toolchain(name):
        if name not in toolchains:
            toolchains[name] = Toolchain(name, locations, catalog)
        return toolchains[name]

    main_toolchain = toolchain(manifest["toolchain"])
    components = manifest.get("components", {})
    archived = {m.lower() for entry in manifest.get("static_libraries", []) for m in entry["members"]}
    objects, by_name = [], {}
    for unit in manifest["translation_units"]:
        source = (ROOT / unit["source"]).resolve()
        if not source.is_file():
            raise SystemExit("Missing source: " + unit["source"])
        component = components.get(unit["component"]) if unit.get("component") else None
        if unit.get("component") and (component is None or not unit["source"].startswith(component["source_prefix"])):
            raise SystemExit("Undeclared source component: " + unit["source"])
        compile_toolchain = toolchain(component["toolchain"]) if component else main_toolchain
        obj = inside(out / "obj" / unit["obj"], out)
        if unit["obj"].lower() in by_name:
            raise SystemExit("Duplicate object name: " + unit["obj"])
        by_name[unit["obj"].lower()] = obj
        if unit["obj"].lower() not in archived:
            objects.append(obj)
        includes = [locations.folder(x) for x in manifest.get("include_dirs_first", [])]
        includes += [source.parent, ROOT / "src", compile_toolchain.root / "include", compile_toolchain.sdk / "include"]
        includes += [locations.folder(x) for x in (component or {}).get("include_dirs_after", [])]
        includes += [locations.folder(x) for x in manifest.get("include_dirs", [])]
        flags = [locations.expand(f) for f in manifest["compile_flag_sets"][unit["flags"]]]
        argument = unit.get("source_argument", source.name)
        work = inside(out / "work" / obj.stem, out)
        command = [compile_toolchain.cl, *flags, *("/I" + str(x.resolve()) for x in includes), "/Fo" + str(obj),
                   "/Fd" + str(work / "compiler.pdb"), argument]
        receipt = {"argv": [str(x) for x in command], "source_sha256": digest(source)}
        receipt_path = obj.with_suffix(".receipt.json")
        if args.only is None or unit["obj"] in args.only:
            work.mkdir(parents=True, exist_ok=True)
            obj.parent.mkdir(parents=True, exist_ok=True)
            obj.unlink(missing_ok=True)
            run(command, source.parent, dict(compile_toolchain.env, TMP=str(work), TEMP=str(work)), work / "compile.log")
            if not obj.is_file():
                raise SystemExit("The compiler wrote no object: " + str(obj))
            receipt_path.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
            print("compiled", unit["source"], flush=True)
        elif not obj.is_file() or not receipt_path.is_file() or \
                json.loads(receipt_path.read_text(encoding="utf-8")) != receipt:
            raise SystemExit("Object is missing or was compiled from other inputs; build it again: " + unit["obj"])

    tc = main_toolchain
    archives = {}
    for entry in manifest.get("static_libraries", []):
        archive = inside(out / "lib" / (entry["name"] + ".lib"), out)
        archive.parent.mkdir(parents=True, exist_ok=True)
        rsp = archive.with_suffix(".rsp")
        response_file(rsp, ["/OUT:" + str(archive), "/NOLOGO", *(by_name[m.lower()] for m in entry["members"])])
        archive.unlink(missing_ok=True)
        run([tc.lib, "@" + str(rsp)], out, tc.env, archive.with_suffix(".log"))
        archives[entry["name"]] = archive
    libraries = []
    for value in manifest["link_libraries"]:
        if value.startswith("@"):
            libraries.append(archives[value[1:]])
        elif "/" in value or "\\" in value:
            libraries.append(locations.folder(value).resolve())
        else:
            libraries.append(value)
    dll = inside(out / (module + ".dll"), out)
    link_arguments = [*manifest["link_flags"], "/OUT:" + str(dll), "/PDB:" + str(out / (module + ".pdb")),
                      "/IMPLIB:" + str(out / (module + ".lib")), "/MAP:" + str(out / (module + ".map")),
                      "/LIBPATH:" + str(tc.root / "lib"), "/LIBPATH:" + str(tc.sdk / "lib"), *objects, *libraries]
    response_file(out / (module + ".rsp"), link_arguments)
    dll.unlink(missing_ok=True)
    run([tc.link, "@" + str(out / (module + ".rsp"))], out, tc.env, out / "link.log")

    original = None
    if "DEFFILES_ORIGINALS" in locations.values:
        candidate_original = locations.get("DEFFILES_ORIGINALS") / (module + ".dll")
        if candidate_original.is_file():
            original = candidate_original.read_bytes()
    recorded = manifest.get("original_stamp")
    if recorded is None and original is not None:
        fields = stamp_fields(original)
        recorded = {k: original[p:p + n].hex() for k, (p, n) in fields.items()}
        print("Stamp of the original (not yet in the manifest):", json.dumps(recorded))
    stamped = inside(out / (module + "_stamped.dll"), out)
    try:
        stamped.write_bytes(apply_stamp(dll.read_bytes(), recorded or {}))
    except SystemExit as problem:
        print("Stamp not applied:", problem)
        stamped.write_bytes(dll.read_bytes())
    embedded = manifest.get("manifest_resource")
    if embedded:
        source = (ROOT / embedded["source"]).resolve()
        for image in (dll, stamped):
            run([tc.mt, "-nologo", "-manifest", source, "-outputresource:%s;#%d" % (image, embedded["resource_id"])],
                out, tc.env, out / ("mt_" + image.stem + ".log"))

    candidate = stamped.read_bytes()
    sha = hashlib.sha256(candidate).hexdigest()
    identical = sha == manifest["original_sha256"]
    print("Module:", module)
    print("Stamped SHA256:", sha)
    print("Original SHA256:", manifest["original_sha256"])
    if original is not None:
        print("Raw differing bytes:", differing_bytes(original, dll.read_bytes()))
        print("Stamped differing bytes:", differing_bytes(original, candidate))
        if original != candidate:
            section_report(original, candidate)
    print("RESULT:", "IDENTICAL" if identical else "DIFFERENT")
    return identical


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    modules = sorted(p.stem for p in (HERE / "sources").glob("*.json"))
    parser.add_argument("--module", required=True, help="one of %s, or all" % ", ".join(modules))
    for option, variable, meaning in LOCATIONS:
        parser.add_argument("--" + option, help=f"{meaning} (default: %%{variable}%%)")
    parser.add_argument("--out", type=Path, help="output folder (default build/out); each module goes to <out>/<module>, emptied first")
    parser.add_argument("--only", nargs="*", help="recompile only these object files and reuse the others")
    args = parser.parse_args()
    selected = modules if args.module == "all" else [args.module]
    if any(m not in modules for m in selected):
        parser.error("unknown module " + args.module)
    locations = Locations(args)
    catalog = json.loads((HERE / "toolchains.json").read_text(encoding="utf-8"))
    results = {m: build(m, args, locations, catalog) for m in selected}
    if len(results) > 1:
        for m, ok in results.items():
            print("%-20s %s" % (m, "IDENTICAL" if ok else "DIFFERENT"))
    return 0 if all(results.values()) else 1


if __name__ == "__main__":
    sys.exit(main())
