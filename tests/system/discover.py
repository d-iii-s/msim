#!/usr/bin/env python3

import argparse
import configparser
import os
import pathlib
import re
import sys

ARCHS = {
    "mips32": {
        "name": "MIPS 32",
    },
    "riscv32": {
        "name": "RISC-V 32"
    },
    "sys": {
        "name": "SYSTEM"
    }
}
ARCH_LIST = ["mips32", "riscv32"]

TESTS_ROOT = pathlib.Path("src/tests")
SHARED_ROOT = pathlib.Path("src/shared")
LINKER_SCRIPTS_ROOT = pathlib.Path("src")

class TestCase:
    all_ = []

    @staticmethod
    def make(arch, name):
        res = TestCase(arch, name)
        TestCase.all_.append(res)
        print(f"Found test {name} for {arch}", file=sys.stderr)
        return res

    def get_all():
        return TestCase.all_

    def __init__(self, arch, name):
        self.arch = arch
        self.name = name
        self.internal_name = name
        self.msim_conf = None
        self.msim_conf_appended = None
        self.msim_commands = None
        self.exit_code = 0
        self.min_time_ms = 0
        self.bootloader_asm = None
        self.bootloader_lds = None
        self.kernel_asm = None
        self.kernel_c = None
        self.kernel_lds = None
        self.guest_expected = None
        self.host_expected = None
        self.extra_asm = []
        self.extra_data = []

    def load_extras(self, test_dir):
        config_file = test_dir.joinpath("test.ini")
        if not config_file.exists():
            return
        config = configparser.ConfigParser(allow_unnamed_section=True)
        config.read(config_file)
        def load_it(name, converter=lambda x: x):
            self.__dict__[name] = converter(config.get(
                    configparser.UNNAMED_SECTION,
                    name,
                    fallback=self.__dict__[name]
            ))
        load_it('name')
        load_it('exit_code', int)
        load_it('min_time_ms', int)

    def get_arch(self):
        return self.arch

    def get_name(self):
        return self.name

    def get_expected_exit_code(self):
        return self.exit_code

    def get_min_time_ms(self):
        return self.min_time_ms

    def get_target_filename(self):
        return self.internal_name.replace("/", "__").replace("-", "_") + f"__{self.arch}"

    def get_msim_conf(self):
        return self.msim_conf

    def get_msim_appended_conf(self):
        return self.msim_conf_appended

    def get_msim_commands(self):
        return self.msim_commands

    def get_bootloader_asm(self):
        return self.bootloader_asm

    def get_bootloader_ldscript(self):
        return self.bootloader_lds

    def get_kernel_asm(self):
        return self.kernel_asm

    def get_kernel_c(self):
        return self.kernel_c

    def get_kernel_ldscript(self):
        return self.kernel_lds

    def get_guest_expected(self):
        return self.guest_expected

    def get_host_expected(self):
        return self.host_expected

    def get_extra_asm(self):
        return self.extra_asm

    def get_extra_data(self):
        return self.extra_data

    def set_extra_asm(self, items):
        self.extra_asm = items

    def set_extra_data(self, items):
        self.extra_data = items

    def set_msim_conf(self, path, appended=[]):
        self.msim_conf = path
        self.msim_conf_appended = appended

    def set_msim_commands(self, path):
        self.msim_commands = path

    def set_bootloader(self, asm, lds):
        self.bootloader_asm = asm
        self.bootloader_lds = lds

    def set_kernel(self, asm, c, lds):
        self.kernel_asm = asm
        self.kernel_c = c
        self.kernel_lds = lds

    def set_guest_expected(self, path):
        self.guest_expected = path

    def set_host_expected(self, path):
        self.host_expected = path


def discover_test_dirs_impl():
    for base_path in TESTS_ROOT.glob("*/*"):
        if not base_path.is_dir():
            continue
        yield {
            'path': base_path,
            'name': f"{base_path.parent.name}/{base_path.name}"
        }

def discover_test_dirs():
    return sorted(
        discover_test_dirs_impl(),
        key=lambda element: element['path']
    )

def find_nearest_file(start, filename, fallback_path=None, missing_file_is_fine=False):
    # TODO: anchor this better
    iters = 5
    it = start.resolve()
    while True:
        iters = iters - 1
        if iters == 0:
            if fallback_path is not None:
                return fallback_path
            else:
                if missing_file_is_fine:
                    return None
                else:
                    raise Exception(f"No {filename} found in {start} or above.")
        actual_path = it.joinpath(filename)
        if actual_path.exists():
            return actual_path
        it = it.parent

def find_one_of(start, *args):
    for f in args:
        if f is None:
            return None
        path = start.joinpath(f)
        if path.exists():
            return path
    raise Exception(f"None of {args} exists in {start}")

def referenced_bin_names(conf_files):
    names = set()
    for conf_file in conf_files:
        text = conf_file.read_text()
        names.update(m.group(1) for m in re.finditer(r'load\s+"([^"]+)\.bin"', text))
    return names - {"boot", "kernel"}

def resolve_extra(base_path, name, arch):
    for candidate_dir in [base_path, SHARED_ROOT]:
        src = candidate_dir.joinpath(f"{name}.{arch}.S")
        if src.exists():
            ldscript = base_path.joinpath(f"{name}.{arch}.lds")
            if not ldscript.exists():
                ldscript = LINKER_SCRIPTS_ROOT.joinpath(f"{name}.{arch}.lds")
            if not ldscript.exists():
                ldscript = LINKER_SCRIPTS_ROOT.joinpath(f"boot.{arch}.lds")
            return ("asm", name, src, ldscript)
    data_file = base_path.joinpath(f"{name}.bin")
    if data_file.exists():
        return ("data", name, data_file)
    raise Exception(f"No source or data found for '{name}.bin' referenced from {base_path}'s msim.conf")

def discover_extras(test, base_path, arch):
    conf_files = [test.get_msim_conf()] + test.get_msim_appended_conf()
    if test.get_msim_commands() is not None:
        conf_files.append(test.get_msim_commands())

    resolved = [resolve_extra(base_path, name, arch) for name in sorted(referenced_bin_names(conf_files))]
    test.set_extra_asm([i[1:] for i in resolved if i[0] == "asm"])
    test.set_extra_data([i[1:] for i in resolved if i[0] == "data"])

def discover_expected_outputs(test, base_path, arch):
    test.set_guest_expected(find_one_of(
            base_path,
            f"guest.{arch}.expected",
            "guest.expected"
    ))
    test.set_host_expected(find_one_of(
            base_path,
            f"host.{arch}.expected",
            "host.expected"
    ))

def discover_msim_conf(test, base_path, test_type, arch):
    appended_files = [
        find_nearest_file(base_path, f"msim.{test_type}.{arch}.conf.append", None, True),
        find_nearest_file(base_path, f"msim.{arch}.conf.append", None, True),
        find_nearest_file(base_path, f"msim.{test_type}.conf.append", None, True),
        find_nearest_file(base_path, "msim.conf.append", None, True),
    ]
    test.set_msim_conf(
            find_nearest_file(
                base_path,
                f"msim.{arch}.conf",
                TESTS_ROOT.joinpath(f"msim.{test_type}.{arch}.conf")
            ),
            [i for i in appended_files if i is not None]
    )
    commands_file = base_path.joinpath("msim.commands")
    if commands_file.exists():
        test.set_msim_commands(commands_file)


def print_makefile(tests, output):
    build_phony = " ".join(["build_" + t.get_target_filename() for t in tests])
    print("# Generated file. Do not edit, do not commit", file=output)
    print(f"\n.PHONY: all clean {build_phony}\n\n", file=output)
    print(f"all: {build_phony}\n", file=output)
    print("include toolchain.mk\n\n", file=output)
    print(f"-include local.mk\n", file=output)

    cleanable_files = []

    for test in tests:
        target_dir = test.get_target_filename()
        top_target = "build_" + target_dir
        image_dir = f"images/{target_dir}"
        make_arch = test.get_arch().upper()

        subtargets = []
        def subtarget(target, deps, command, is_versioned=True):
            def fix_dep_path(path):
                if isinstance(path, str):
                    if path.startswith("./"):
                        return f"{image_dir}/{path[2:]}"
                return str(path)
            target_path = f"{image_dir}/{target}"
            subtargets.append({
                    "target": target_path,
                    "deps": " ".join([fix_dep_path(i) for i in deps]),
                    "command": command,
            })
            if not is_versioned:
                cleanable_files.append(target_path)

        subtarget(
                "msim.conf",
                [test.get_msim_conf()] + test.get_msim_appended_conf(),
                "cat $^ > $@" + ("; echo quit >> $@" if test.get_arch() == "sys" else "")
        )
        if test.get_msim_commands() is not None:
            subtarget(
                    "msim.commands",
                    [test.get_msim_commands()],
                    "cat < $< > $@"
            )

        subtarget(
                "guest.expected",
                [test.get_guest_expected()],
                "cat < $< > $@"
        )
        subtarget(
                "host.expected",
                [test.get_host_expected()],
                "cat < $< > $@"
        )
        if test.get_bootloader_asm() is not None:
            subtarget(
                    "boot.o",
                    [test.get_bootloader_asm()],
                    f"$({make_arch}_AS) $({make_arch}_ASFLAGS) -c -o $@ $<",
                    False
            )
            ldscript = test.get_bootloader_ldscript()
            subtarget(
                    "boot.raw",
                    ["./boot.o", ldscript],
                    f"$({make_arch}_LD) $({make_arch}_LDFLAGS) -T {ldscript} -o $@ $<",
                    False
            )
            subtarget(
                    "boot.bin",
                    ["./boot.raw"],
                    f"$({make_arch}_OBJCOPY) -O binary $< $@"
            )
        if test.get_kernel_asm():
            ldscript = test.get_kernel_ldscript()
            objs = []
            for src in test.get_kernel_asm():
                target = os.path.basename(src) + ".o"
                subtarget(
                        target,
                        [src],
                        f"$({make_arch}_AS) $({make_arch}_ASFLAGS) -c -o $@ $<",
                        False
                )
                objs.append(target)
            for src in test.get_kernel_c():
                target = os.path.basename(src) + ".o"
                subtarget(
                        target,
                        [src],
                        f"$({make_arch}_CC) $({make_arch}_CFLAGS) -c -o $@ $<",
                        False
                )
                objs.append(target)
            subtarget(
                    "kernel.raw",
                    [f"./{i}" for i in objs],
                    f"$({make_arch}_LD) $({make_arch}_LDFLAGS) -T {ldscript} -o $@ $^",
                    False
            )
            subtarget(
                    "kernel.bin",
                    ["./kernel.raw"],
                    f"$({make_arch}_OBJCOPY) -O binary $< $@"
            )

        for name, src, ldscript in test.get_extra_asm():
            subtarget(
                    f"{name}.o",
                    [src],
                    f"$({make_arch}_AS) $({make_arch}_ASFLAGS) -c -o $@ $<",
                    False
            )
            subtarget(
                    f"{name}.raw",
                    [f"./{name}.o", ldscript],
                    f"$({make_arch}_LD) $({make_arch}_LDFLAGS) -T {ldscript} -o $@ $<",
                    False
            )
            subtarget(
                    f"{name}.bin",
                    [f"./{name}.raw"],
                    f"$({make_arch}_OBJCOPY) -O binary $< $@"
            )

        for name, src in test.get_extra_data():
            subtarget(
                    f"{name}.bin",
                    [src],
                    "cat < $< > $@"
            )

        subtarget_deps = " ".join([i["target"] for i in subtargets])
        print(f"{top_target}: {subtarget_deps}\n", file=output)
        print(f"{image_dir}:\n\tmkdir -p {image_dir}\n", file=output)
        for i in subtargets:
            print(f"{i['target']}: {i['deps']} | {image_dir}", file=output)
            print(f"\t{i['command']}\n", file=output)

        print(file=output)

    print("\nclean:\n\trm -f " + " ".join(cleanable_files), file=output)


def print_bats(tests, output):
    build_phony = " ".join(["build_" + t.get_target_filename() for t in tests])
    print("#!/usr/bin/env bats\n", file=output)
    print("# Generated file. Do not edit but commit\n", file=output)
    print("load \"common\"\n\n", file=output)

    for test in tests:
        target_dir = test.get_target_filename()
        image_dir = f"images/{target_dir}"
        test_arch = ARCHS[test.get_arch()]['name']
        test_name = test.get_name()

        print(f"@test \"{test_arch}: {test_name}\" {{", file=output)
        if test.get_arch() == 'sys':
            prefix = ""
            if test.get_expected_exit_code() != 0:
                prefix = "exit_success=false "
            print(f"     {prefix}msim_run_sys \"{image_dir}\"", file=output)
        else:
            prefix = ""
            if test.get_min_time_ms() != 0:
                prefix = f"min_time_ms={test.get_min_time_ms()} "

            print(f"    {prefix}msim_run_code \"{image_dir}\"", file=output)
        print("}\n", file=output)

def main():
    args = argparse.ArgumentParser(description='Discover MSIM system tests')
    args.add_argument('--makefile',
        default=None,
        dest='makefile',
        help='Where to place the makefile code for rebuilding the tests.'
    )
    args.add_argument('--bats',
        default=None,
        dest='bats',
        help='Where to place the BATS launcher for the tests.'
    )
    config = args.parse_args()

    for base in discover_test_dirs():
        if base['path'].joinpath("msim.sys.conf").exists():
            # Special test of MSIM itself without running any code
            test = TestCase.make('sys', base['name'])
            test.load_extras(base['path'])
            test.set_msim_conf(base['path'].joinpath("msim.sys.conf"))
            discover_extras(test, base['path'], 'sys')
            discover_expected_outputs(test, base['path'], 'sys')
            continue

        kernel_c = find_nearest_file(base['path'], "kernel.c", None, True)
        if kernel_c is not None:
            # Test using compiled C code
            for arch in ARCH_LIST:
                test = TestCase.make(arch, base['name'])
                test.load_extras(base['path'])
                test.set_kernel(
                        [
                            SHARED_ROOT.joinpath(f"kernelhead.{arch}.S"),
                        ],
                        [
                            kernel_c,
                        ],
                        LINKER_SCRIPTS_ROOT.joinpath(f"kernel.{arch}.lds")
                )
                test.set_bootloader(
                        SHARED_ROOT.joinpath(f"boot.{arch}.S"),
                        LINKER_SCRIPTS_ROOT.joinpath(f"boot.{arch}.lds")
                )
                discover_msim_conf(test, base['path'], 'kernel', arch)
                discover_extras(test, base['path'], arch)
                discover_expected_outputs(test, base['path'], arch)
            continue
        # Otherwise, an arch-specific kernel (C or assembly), one arch at a time
        for arch in ARCH_LIST:
            kernel_c_file = base['path'].joinpath(f"kernel.{arch}.c")
            kernel_file = base['path'].joinpath(f"kernel.{arch}.S")
            if kernel_c_file.exists():
                test = TestCase.make(arch, base['name'])
                test.load_extras(base['path'])
                test.set_kernel(
                        [
                            SHARED_ROOT.joinpath(f"kernelhead.{arch}.S"),
                        ],
                        [
                            kernel_c_file,
                        ],
                        LINKER_SCRIPTS_ROOT.joinpath(f"kernel.{arch}.lds")
                )
            elif kernel_file.exists():
                test = TestCase.make(arch, base['name'])
                test.load_extras(base['path'])
                test.set_kernel(
                        [
                            SHARED_ROOT.joinpath(f"kernelhead.{arch}.S"),
                            kernel_file,
                        ],
                        [
                        ],
                        LINKER_SCRIPTS_ROOT.joinpath(f"kernel.{arch}.lds")
                )
            else:
                continue
            test.set_bootloader(
                    SHARED_ROOT.joinpath(f"boot.{arch}.S"),
                    LINKER_SCRIPTS_ROOT.joinpath(f"boot.{arch}.lds")
            )
            discover_msim_conf(test, base['path'], 'kernel', arch)
            discover_extras(test, base['path'], arch)
            discover_expected_outputs(test, base['path'], arch)

        for arch in ARCH_LIST:
            boot_file = base['path'].joinpath(f"boot.{arch}.S")
            if not boot_file.exists():
                continue
            test = TestCase.make(arch, base['name'])
            test.load_extras(base['path'])
            test.set_bootloader(
                    boot_file,
                    find_nearest_file(base['path'], f"boot.{arch}.lds")
            )
            discover_msim_conf(test, base['path'], 'boot', arch)
            discover_extras(test, base['path'], arch)
            discover_expected_outputs(test, base['path'], arch)

    if config.makefile:
        with open(config.makefile, "wt") as f:
            print_makefile(TestCase.get_all(), f)
    if config.bats:
        with open(config.bats, "wt") as f:
            print_bats(TestCase.get_all(), f)

if __name__ == '__main__':
    main()
