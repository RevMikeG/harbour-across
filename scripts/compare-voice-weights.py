#!/usr/bin/env python3
"""Compare Piper and Sherpa ONNX model identities."""

import argparse
import hashlib
import json
import onnx
import numpy as np

from onnx import numpy_helper
from pathlib import Path


def digest(data):
    return hashlib.sha256(data).hexdigest()


def tensor_identity(tensor):
    array = numpy_helper.to_array(tensor)

    return {
        "shape": list(array.shape),
        "dtype": str(array.dtype),
        "sha256": digest(
            np.ascontiguousarray(array).tobytes()
        ),
    }


def inspect(path):
    model = onnx.load(str(path))

    tensors = {
        t.name: tensor_identity(t)
        for t in model.graph.initializer
    }

    return {
        "file_sha256": digest(path.read_bytes()),
        "graph_sha256": digest(
            model.graph.SerializeToString(
                deterministic=True
            )
        ),
        "ir_version": model.ir_version,
        "opsets": {
            o.domain: o.version
            for o in model.opset_import
        },
        "producer": model.producer_name,
        "producer_version": model.producer_version,
        "nodes": len(model.graph.node),
        "initializers": tensors,
        "metadata": {
            p.key: p.value
            for p in model.metadata_props
        },
    }


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("piper", type=Path)
    parser.add_argument("sherpa", type=Path)
    parser.add_argument("--out", type=Path)
    args = parser.parse_args()

    p = inspect(args.piper)
    s = inspect(args.sherpa)

    common = (
        set(p["initializers"])
        & set(s["initializers"])
    )

    changed = sorted(
        name for name in common
        if p["initializers"][name]
        != s["initializers"][name]
    )

    piper_only = sorted(
        set(p["initializers"])
        - set(s["initializers"])
    )

    sherpa_only = sorted(
        set(s["initializers"])
        - set(p["initializers"])
    )

    report = {
        "piper_sha256": p["file_sha256"],
        "sherpa_sha256": s["file_sha256"],
        "graph_identical":
            p["graph_sha256"] == s["graph_sha256"],
        "opsets_identical":
            p["opsets"] == s["opsets"],
        "ir_version_identical":
            p["ir_version"] == s["ir_version"],
        "piper_nodes": p["nodes"],
        "sherpa_nodes": s["nodes"],
        "piper_initializers": len(p["initializers"]),
        "sherpa_initializers": len(s["initializers"]),
        "matching_initializers": len(common)-len(changed),
        "changed_initializers": changed,
        "piper_only_initializers": piper_only,
        "sherpa_only_initializers": sherpa_only,
        "all_initializers_identical": not (
            changed or piper_only or sherpa_only
        ),
        "piper_metadata": p["metadata"],
        "sherpa_metadata": s["metadata"],
    }

    print(json.dumps(report, indent=2))

    if args.out:
        args.out.write_text(
            json.dumps(report, indent=2) + "\n"
        )


if __name__ == "__main__":
    main()
