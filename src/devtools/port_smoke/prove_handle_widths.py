#!/usr/bin/env python3
"""Prove bit preservation at direct fixed-list handle conversions in one ARM64 function.

Run from the source root with the target's Xcode common-args.resp and z3-solver.
Exit 1 for a counterexample and 2 for an unsupported or missing check.
"""
import argparse
import json
import subprocess
import sys
from pathlib import Path

import z3


def nodes(node, parents=()):
    yield node, parents
    for child in node.get("inner", []):
        yield from nodes(child, (*parents, node))


def ast(source, function, args_file):
    sdk = subprocess.check_output(["xcrun", "--sdk", "macosx", "--show-sdk-path"], text=True).strip()
    output = subprocess.check_output([
        "xcrun", "clang++", "-target", "arm64-apple-macos12.0", "-isysroot", sdk,
        "@" + str(args_file), "-I" + str(source.parent), "-Wno-c++11-narrowing", "-w",
        "-fsyntax-only", "-Xclang", "-ast-dump=json", "-Xclang", "-ast-dump-filter=" + function,
        str(source),
    ], text=True)
    decoder = json.JSONDecoder()
    while output.strip():
        output = output.lstrip()
        node, end = decoder.raw_decode(output)
        if node.get("name") == function.split("::")[-1] and any(
            c["kind"] == "CompoundStmt" for c in node.get("inner", [])
        ):
            yield node
        output = output[end:]


def type_name(node):
    t = node["type"]
    return t.get("desugaredQualType", t["qualType"])


def scalar_type(node):
    name = type_name(node)
    if name.endswith("*"):
        return 64, False
    bits = {"int": 32, "long": 64, "long long": 64}.get(name.removeprefix("unsigned "))
    if bits is None:
        raise ValueError(f"unsupported ARM64 scalar type {name}")
    return bits, not name.startswith("unsigned ")


def convert(value, signed, width):
    delta = width - value.size()
    if delta == 0:
        return value
    if delta < 0:
        return z3.Extract(width - 1, 0, value)
    return (z3.SignExt if signed else z3.ZeroExt)(delta, value)


def list_method(node):
    if node.get("kind") != "CXXMemberCallExpr":
        return None
    member = node["inner"][0]
    if member["kind"] != "MemberExpr" or not member.get("inner"):
        return None
    receiver = member["inner"][0]
    while True:
        if type_name(receiver).removeprefix("const ").startswith("CUtlFixedLinkedList<"):
            return member.get("name")
        if receiver["kind"] not in {"ImplicitCastExpr", "ParenExpr"}:
            return None
        receiver = receiver["inner"][0]


def conversion_sites(function):
    for source, parents in nodes(function):
        method = list_method(source)
        is_result = method in {"Head", "Tail", "Next", "Previous", "AddToHead", "AddToTail"}
        is_pointer = (source.get("kind") == "DeclRefExpr"
                      and source["referencedDecl"]["kind"] == "ParmVarDecl"
                      and type_name(source).endswith("*"))
        if not (is_result or is_pointer):
            continue
        chain = []
        child = source
        for parent in reversed(parents):
            if parent["kind"] in {"ParenExpr", "ExprWithCleanups"}:
                child = parent
                continue
            if "castKind" in parent:
                chain.append(parent)
                child = parent
                continue
            if is_pointer and list_method(parent) != "Remove":
                break
            if is_result and not (parent["kind"] in {"ReturnStmt", "VarDecl"}
                                  or (parent.get("opcode") == "=" and parent["inner"][1] is child)):
                raise ValueError(f"unmodeled use of {method} in {parent['kind']}")
            yield method or "Remove argument", source, chain
            break


def prove(source, chain):
    value = original = z3.BitVec("handle", 64)
    width, signed = scalar_type(source)
    if width != 64:
        raise ValueError("expected a native-width source")
    for cast in chain:
        if cast["castKind"] not in {"LValueToRValue", "NoOp", "IntegralCast",
                                    "PointerToIntegral", "IntegralToPointer", "BitCast"}:
            raise ValueError(f"unmodeled cast {cast['castKind']}")
        width, dest_signed = scalar_type(cast)
        value = convert(value, signed, width)
        signed = dest_signed
    restored = convert(value, signed, 64)
    solver = z3.Solver()
    solver.add(restored != original)
    result = solver.check()
    if result == z3.unsat:
        return None
    if result != z3.sat:
        raise ValueError(f"solver returned {result}")
    # Prefer a readable, aligned witness when one exists at the 4 GiB boundary.
    if solver.check(original == 1 << 32) != z3.sat:
        solver.check()
    model = solver.model()
    return f"{model.eval(original).as_long():#018x} becomes {model.eval(restored).as_long():#018x}"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("args_file", type=Path)
    parser.add_argument("source", type=Path)
    parser.add_argument("function")
    args = parser.parse_args()
    checked = failures = 0
    try:
        for function in ast(args.source, args.function, args.args_file):
            for label, source, chain in conversion_sites(function):
                witness = prove(source, chain)
                print(f"{args.function} {label}: {witness or 'proved'}")
                checked += 1
                failures += witness is not None
        if not checked:
            raise ValueError("no supported conversion sites found")
    except (ValueError, subprocess.CalledProcessError) as error:
        print(error, file=sys.stderr)
        return 2
    return int(failures > 0)


if __name__ == "__main__":
    sys.exit(main())
