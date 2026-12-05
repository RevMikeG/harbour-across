#!/usr/bin/env python3
"""Host-side experimental M2M-100 conversion and direct translation smoke test."""
import argparse
import hashlib
import json
from pathlib import Path

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--revision", required=True, help="Immutable 40-character Hugging Face commit SHA")
    p.add_argument("--out", type=Path, required=True)
    p.add_argument("--from-code", default="de")
    p.add_argument("--to-code", default="fr")
    p.add_argument("--text", default="Der Zug fährt morgen um acht Uhr ab.")
    a = p.parse_args()
    import re
    if not re.fullmatch("[0-9a-f]{40}", a.revision):
        p.error("Pin an immutable upstream revision")
    if a.from_code == a.to_code:
        p.error("Select different languages")
    if a.out.exists():
        p.error("Output already exists")
    import ctranslate2
    from transformers import M2M100Tokenizer
    from huggingface_hub import snapshot_download
    source = snapshot_download(repo_id="facebook/m2m100_418M", revision=a.revision)
    tokenizer = M2M100Tokenizer.from_pretrained(source, local_files_only=True)
    tokenizer.get_lang_id(a.from_code)
    tokenizer.get_lang_id(a.to_code)
    converter = ctranslate2.converters.TransformersConverter(source)
    converter.convert(str(a.out), quantization="int8")
    tokenizer.save_pretrained(str(a.out / "tokenizer"))
    tokenizer.src_lang = a.from_code
    tokens = tokenizer.convert_ids_to_tokens(tokenizer.encode(a.text))
    target = tokenizer.convert_ids_to_tokens([tokenizer.get_lang_id(a.to_code)])
    translator = ctranslate2.Translator(str(a.out), device="cpu", compute_type="int8",
                                       inter_threads=1, intra_threads=2)
    result = translator.translate_batch([tokens], target_prefix=[target], beam_size=1)[0]
    output = tokenizer.decode(tokenizer.convert_tokens_to_ids(result.hypotheses[0]), skip_special_tokens=True)
    print(f"{a.from_code} -> {a.to_code}: {output}")
    if not output.strip():
        raise SystemExit("Empty result")
    files = {}
    for path in sorted(a.out.rglob("*")):
        if path.is_file():
            h = hashlib.sha256()
            with path.open("rb") as f:
                for data in iter(lambda: f.read(1024*1024), b""):
                    h.update(data)
            files[str(path.relative_to(a.out))] = {"sha256": h.hexdigest(), "bytes": path.stat().st_size}
    (a.out / "lingua-experimental.json").write_text(json.dumps({
        "source": "facebook/m2m100_418M", "revision": a.revision, "license": "MIT",
        "engine": "ctranslate2", "engine_version": ctranslate2.__version__,
        "quantization": "int8", "languages": sorted(tokenizer.lang_code_to_id),
        "files": files, "native_validation": "pending", "host_smoke": {"from": a.from_code, "to": a.to_code,
        "input": a.text, "output": output}}, indent=2)+"\n")
    print("Host smoke test only: no Sailfish engine or public download enabled.")

if __name__ == "__main__":
    main()
