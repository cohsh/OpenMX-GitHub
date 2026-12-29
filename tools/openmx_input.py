"""Check or derive a conventional OpenMX 4.0 input without running OpenMX."""

import argparse
import math
import os
import re
import sys
from pathlib import Path

from openmx_cli import actions, json_main, number, require


SPECIES = "definition.of.atomic.species"
ATOMS = "atoms.speciesandcoordinates"
CELL = "atoms.unitvectors"


def keyword(name):
    # Input_std.c supports both the current spelling and its legacy alias.
    key = name.lower()
    return "system.currentdirectory" if key == "system.currrentdirectory" else key


def integer(value, field):
    require(re.fullmatch(r"[+-]?[0-9]+", value), f"{field} requires an integer")
    result = int(value)
    require(-2147483648 <= result <= 2147483647, f"{field} exceeds the integer range")
    return result


def real(value, field):
    # The C reader uses %lf and can silently stop at a Fortran D exponent.
    require(re.fullmatch(r"[+-]?(?:[0-9]+\.?[0-9]*|\.[0-9]+)(?:[Ee][+-]?[0-9]+)?", value),
            f"{field} requires a decimal number")
    return number(value)


def logical(value, field):
    yes = {"on", "yes", "true", ".true.", "ok"}
    require(value.lower() in yes | {"off", "no", "false", ".false.", "ng"},
            f"invalid logical value for {field}")
    return value.lower() in yes


def assignments(items, normalize=str):
    settings = {}
    for item in items:
        name, sep, value = item.partition("=")
        require(sep and name and value, "use NAME=VALUE for each replacement")
        key = normalize(name)
        require(key not in settings, f"duplicate replacement for {key}")
        settings[key] = value
    return settings


def grid(value, field):
    dims = [integer(x, field) for x in value.split()]
    require(len(dims) == 3 and min(dims) > 0, f"{field} requires three positive integers")
    return dims


def basis_info(spec, optimize):
    stem, _, channels = spec.partition("-")
    require(re.fullmatch(r"[A-Za-z0-9_][A-Za-z0-9_.]*", stem), "invalid PAO file stem")
    levels = {}
    while channels:
        match = re.match(r"([spdfg])([0-9]{1,3})(?:>([0-9]{1,3}))?", channels)
        require(match, f"invalid channel in {spec}")
        label, size, contracted = match.groups()
        require(label not in levels, f"duplicate {label} channel in {spec}")
        require(bool(contracted) == optimize, f"check contraction syntax and orbitalOpt.Method for {spec}")
        require(0 < int(contracted or size) <= int(size), f"invalid channel count in {spec}")
        levels[label] = int(size)
        channels = channels[match.end():]
    require(levels, f"missing channel counts in {spec}")
    return dict(basis=spec, pao=stem, channels=levels)


def database_name(folder, stem):
    return folder + "/" + stem + "." + folder.lower()


def database_names(species):
    return sorted({database_name(key.upper(), item[key])
                   for item in species.values() for key in ("pao", "vps")})


def database_file(root, folder, stem):
    path = root / database_name(folder, stem)
    require(root in path.resolve().parents, f"{folder} file is outside the selected database")
    require(path.is_file(), f"missing {folder}/{path.name}")
    return path


def read_header(root, folder, stem, keys):
    """Read the scalar PAO or VPS fields used by SetPara_DFT.c."""
    path = database_file(root, folder, stem)
    fields = {}
    with path.open(encoding="utf-8", errors="replace") as stream:
        for line in stream:
            tokens = line.partition("#")[0].split()
            if len(tokens) >= 2:
                key = tokens[0].lower()
                if key in keys:
                    fields.setdefault(key, tokens[1])
                    if len(fields) == len(keys):
                        break
    require("atomspecies" in fields, f"missing AtomSpecies in {path.name}")
    return fields


def check_database(data, labels, soc, warnings, *, require_soc=False):
    root = Path(data).resolve()
    for label, info in labels.items():
        pao = read_header(root, "PAO", info["pao"], {"atomspecies", "pao.lmax", "pao.mul"})
        vps = read_header(root, "VPS", info["vps"],
                          {"atomspecies", "valence.electron", "j.dependent.pseudo.potentials"})
        atom = real(vps["atomspecies"], "AtomSpecies")
        require(real(pao["atomspecies"], "AtomSpecies") == atom or atom == 0,
                f"PAO and VPS identify different atoms for {label}")
        lmax = integer(pao.get("pao.lmax", ""), "PAO.Lmax")
        count = integer(pao.get("pao.mul", ""), "PAO.Mul")
        for channel, size in info["channels"].items():
            require("spdfg".index(channel) <= lmax and size <= count,
                    f"PAO lacks the requested {channel} channel or multiplicity for {label}")
        flag = "j.dependent.pseudo.potentials"
        info.update(atom_species=atom, pao_lmax=lmax, pao_mul=count,
                    j_dependent=logical(vps.get(flag, "off"), flag))
        if "valence.electron" in vps:
            info["valence_electron"] = real(vps["valence.electron"], "valence.electron")
    if soc and not any(info["j_dependent"] for info in labels.values()):
        require(not require_soc, "missing spin-orbit potential")
        warnings.append("No j-dependent VPS was found. OpenMX 4.0 can disable spin-orbit coupling.")


class OpenMXInput:
    """Index source lines so changes preserve all unrelated text."""

    @classmethod
    def read(cls, path):
        """Preserve line endings when reading a pinned input or replaying a run."""
        return cls(path.read_bytes())

    def __init__(self, text):
        if isinstance(text, bytes):
            text = text.decode("utf-8")
        self.text = text
        self.lines = text.splitlines(keepends=True)
        self.fields = {}
        self.blocks = {}
        active = None
        for index, line in enumerate(self.lines):
            tokens = line.partition("#")[0].split()
            if not tokens:
                require(active not in (ATOMS, SPECIES), f"empty data row at line {index+1}")
                continue
            name = tokens[0]
            if name.startswith("<"):
                key = name[1:].lower()
                require(active is None and key and key not in self.blocks,
                        f"unexpected or repeated block at line {index+1}")
                self.blocks[key] = []
                active = key
            elif name.endswith(">"):
                require(name[:-1].lower() == active, f"unmatched block end at line {index+1}")
                active = None
            elif active:
                self.blocks[active].append((index, tokens))
            else:
                key = keyword(name)
                require(key not in self.fields, f"duplicate {name} at line {index+1}")
                self.fields[key] = (index, tokens)
        require(active is None, f"unclosed block {active}")

    def value(self, name, default=""):
        field = self.fields.get(keyword(name))
        if field is None:
            return default
        require(len(field[1]) > 1, f"missing value for {name}")
        return " ".join(field[1][1:])

    def derive(self, settings=None, bases=None):
        lines = self.lines.copy()
        extra = []
        for name, value in (settings or {}).items():
            key = keyword(name)
            require(re.fullmatch(r"[A-Za-z0-9._-]+", name), "invalid keyword name")
            require(value.strip() and value.isprintable() and "#" not in value, "invalid keyword value")
            require(key not in self.blocks, f"{key} is a block")
            if key in self.fields:
                index, fields = self.fields[key]
                begin = lines[index].index(fields[0]) + len(fields[0])
                tail = lines[index].partition("#")
                comment = " " + tail[1] + tail[2].rstrip("\r\n") if tail[1] else ""
                lines[index] = lines[index][:begin] + " " + value + comment + "\n"
            else:
                extra.append(name + " " + value)
        for label, spec in (bases or {}).items():
            matches = [row for row in self.blocks.get(SPECIES, []) if row[1][0] == label]
            require(len(matches) == 1 and len(matches[0][1]) >= 3, f"unknown or ambiguous species {label}")
            require(spec and spec.isprintable() and " " not in spec and "#" not in spec, "invalid basis specification")
            index, fields = matches[0]
            start = lines[index].index(fields[1], lines[index].index(label) + len(label))
            lines[index] = lines[index][:start] + spec + lines[index][start + len(fields[1]):]
        text = "".join(lines)
        if extra:
            text = text.rstrip("\r\n") + "\n" + "\n".join(extra) + "\n"
        return OpenMXInput(text)

    def check(self, data=None, *, require_soc=False):
        warnings = []
        solver = self.value("scf.EigenvalueSolver").lower()
        require(solver in {"cluster", "band", "dc", "dc-lno", "cluster-lno", "krylov", "egac"},
                "specify a supported conventional scf.EigenvalueSolver")
        spin = self.value("scf.SpinPolarization", "off").lower()
        require(spin in {"on", "off", "nc"}, "invalid scf.SpinPolarization")
        soc = logical(self.value("scf.SpinOrbit.Coupling", "off"), "scf.SpinOrbit.Coupling")
        require(not soc or spin == "nc", "spin-orbit coupling requires noncollinear spin")
        require(spin == "off" or self.value("scf.XcType", "LDA").lower() != "lda",
                "LDA requires scf.SpinPolarization off")
        optimize = self.value("orbitalOpt.Method", "off").lower() != "off"
        require(not optimize or spin != "nc", "noncollinear orbital optimization is unsupported")

        for name in ("scf.energycutoff", "scf.criterion", "scf.ElectronicTemperature"):
            if keyword(name) in self.fields:
                require(real(self.value(name), name) > 0, f"{name} must be positive")
        for name in ("scf.maxIter", "scf.Mixing.History", "scf.Mixing.EveryPulay"):
            if keyword(name) in self.fields:
                require(integer(self.value(name), name) > 0, f"{name} must be positive")
        kgrid = grid(self.value("scf.Kgrid", "4 4 4"), "scf.Kgrid")
        if solver == "band" and kgrid == [1, 1, 1]:
            warnings.append("OpenMX switches a Gamma-only Band run to periodic Cluster.")
        if solver != "band" and "scf.kgrid" in self.fields and max(kgrid) > 1:
            warnings.append("The selected solver does not use the requested Band mesh.")
        ngrid = self.value("scf.Ngrid", "0 0 0")
        fixed = None
        if ngrid != "0 0 0":
            fixed = grid(ngrid, "scf.Ngrid")
            for n in fixed:
                for factor in (2, 3, 5, 7):
                    while n % factor == 0:
                        n //= factor
                require(n == 1, "unsupported scf.Ngrid factor for the stock 4.0 CPU build")
            if "scf.energycutoff" in self.fields:
                warnings.append("Fixed scf.Ngrid takes precedence over scf.energycutoff.")

        unit = self.value("Atoms.SpeciesAndCoordinates.Unit", "Ang").lower()
        require(unit in {"ang", "au", "frac"}, "invalid coordinate unit")
        require(self.value("Atoms.UnitVectors.Unit", "Ang").lower() in {"ang", "au"},
                "invalid lattice vector unit")
        rows = self.blocks.get(CELL, [])
        if CELL in self.blocks:
            require(len(rows) == 3 and all(len(r) == 3 for _, r in rows), "expected three cell vectors")
            a, b, c = [[real(t, CELL) for t in r] for _, r in rows]
            volume = sum(a[i] * (b[i-2] * c[i-1] - b[i-1] * c[i-2]) for i in range(3))
            require(math.isfinite(volume) and volume != 0, "singular or nonfinite unit cell")
            if volume < 0:
                warnings.append("The lattice vectors form a left-handed cell.")
        else:
            require(solver != "band" and unit != "frac", "Band or fractional coordinates require a cell")

        labels = {}
        for index, row in self.blocks.get(SPECIES, []):
            require(len(row) in (3, 4), f"invalid species row at line {index+1}")
            label, spec, vps = row[:3]
            require(label not in labels, f"duplicate species {label}")
            require(re.fullmatch(r"[A-Za-z0-9_][A-Za-z0-9_.+-]*", vps), "invalid VPS file stem")
            labels[label] = dict(basis_info(spec, optimize), vps=vps)
        require(labels and len(labels) == integer(self.value("Species.Number"), "Species.Number"),
                "check Species.Number and Definition.of.Atomic.Species")

        if data is not None:
            check_database(data, labels, soc, warnings, require_soc=require_soc)

        atoms = self.blocks.get(ATOMS, [])
        require(atoms and len(atoms) == integer(self.value("Atoms.Number"), "Atoms.Number"),
                "check Atoms.Number and Atoms.SpeciesAndCoordinates")
        for sequence, (index, row) in enumerate(atoms, 1):
            where = f"atom at line {index+1}"
            require(len(row) >= (12 if spin == "nc" else 7), f"incomplete {where}")
            require(integer(row[0], where) == sequence, f"nonsequential {where}")
            require(row[1] in labels, f"undefined species at line {index+1}")
            values = [real(x, where) for x in row[2:11 if spin == "nc" else 7]]
            require(min(values[3:5]) >= 0, f"negative spin population for {where}")
            if spin == "nc":
                integer(row[11], where)
            if unit == "frac" and any(x < 0 or x > 1 for x in values[:3]):
                warnings.append(f"Check fractional wrapping for {where}.")
        return dict(status="checked", database_checked=data is not None,
                    system=self.value("System.Name", "default"), solver=solver,
                    spin=spin, spin_orbit=soc, atoms=len(atoms), species=labels, coordinate_unit=unit,
                    requested_kgrid=kgrid, fixed_grid=fixed, warnings=warnings)


def database_root(doc, source, data=None):
    """Resolve the database relative to the original launch directory."""
    return Path(data or Path(source).parent / doc.value("DATA.PATH", "../DFT_DATA19")).resolve()


def prepare_case(doc, source, directory, data=None):
    """Relocate a template for a fresh run with an isolated output directory."""
    base = doc.check()
    require(doc.value("scf.restart", "off").lower() in {"off", "alloff"}
            and not logical(doc.value("geoopt.restart", "off"), "geoopt.restart"),
            "use an input without restart dependencies")
    require(re.fullmatch(r"[A-Za-z0-9_][A-Za-z0-9_.+-]*", base["system"]),
            "use a simple System.Name for isolated cases")
    relative = os.path.relpath(database_root(doc, source, data), Path(directory).resolve())
    require(not re.search(r"[\s#]", relative), "use a database path without spaces or #")
    return doc.derive({"System.CurrentDirectory": "./", "DATA.PATH": relative})


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = actions(parser)
    for action in ("check", "derive"):
        sub = commands.add_parser(action)
        sub.add_argument("input", type=Path)
        sub.add_argument("--data", type=Path, help="validate PAO and VPS headers in this database")
        if action == "derive":
            sub.add_argument("output", type=Path)
            sub.add_argument("--set", action="append", default=[], metavar="KEY=VALUE")
            sub.add_argument("--basis", action="append", default=[], metavar="SPECIES=BASIS")
    args = parser.parse_args()
    doc = OpenMXInput.read(args.input)
    if args.action == "derive":
        settings = assignments(args.set, keyword)
        bases = assignments(args.basis)
        require(settings or bases, "no changes requested")
        doc = doc.derive(settings, bases)
    report = doc.check(args.data)
    if args.action == "derive":
        with args.output.open("x", encoding="utf-8", newline="") as stream:
            stream.write(doc.text)
    return report, 0


if __name__ == "__main__":
    sys.exit(json_main(main))
