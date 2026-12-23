"""Persistent answer to "does ml/ml64 encode this instruction shape back to the same bytes?"."""
import json
import re
import tempfile
from pathlib import Path

import coff
from toolchain import assemble_all

HEAD32 = ".686p\n.XMM\n.MODEL FLAT\nOPTION CASEMAP:NONE\nASSUME FS:NOTHING, GS:NOTHING\n"
HEAD64 = "OPTION CASEMAP:NONE\n"
SEGMENT = {False: "SEGMENT BYTE PUBLIC FLAT 'CODE'", True: "SEGMENT BYTE 'CODE'"}
SYMBOL = re.compile(r"\b[A-Za-z]\w*_[0-9a-f]{8,9}\b|__ImageBase")
BATCH = 2000


class Shapes:
    def __init__(self, path, x64):
        self.path, self.x64 = Path(path), x64
        self.known = json.loads(self.path.read_text("utf-8")) if self.path.exists() else {}

    def save(self):
        self.path.write_text(json.dumps(self.known), "utf-8", newline="\n")

    def learn(self, samples):
        """samples: {shape: (text, bytes with relocated fields zeroed, base-independent)}."""
        todo = [(k, *v) for k, v in samples.items() if k not in self.known]
        with tempfile.TemporaryDirectory(prefix="shapes-") as tmp:
            batches = [todo[i:i + BATCH] for i in range(0, len(todo), BATCH)]
            pending = dict(enumerate(batches))
            while pending:
                files = {}
                for n, batch in pending.items():
                    source = Path(tmp, f"s{n}.asm")
                    source.write_text(self._source(batch), "ascii", newline="\n")
                    files[source] = n
                failures = assemble_all([(s, s.with_suffix(".obj")) for s in files], self.x64)
                again = {}
                for source, n in files.items():
                    batch = pending[n]
                    if source in failures:
                        lines = {e[0] for e in failures[source]}
                        first = self._first_line(batch)
                        bad = {(l - first) // 2 for l in lines if l >= first}
                        bad = {b for b in bad if b < len(batch)}
                        if not bad:
                            raise RuntimeError(f"cannot place assembler errors: {failures[source][:3]}")
                        for b in bad:
                            self.known[batch[b][0]] = False
                        again[n] = [e for i, e in enumerate(batch) if i not in bad]
                    elif batch:
                        self._compare(batch, source.with_suffix(".obj").read_bytes())
                pending = {n: b for n, b in again.items() if b}
        self.save()
        return len(todo)

    def _externs(self, batch):
        return sorted({s for _, text, _ in batch for s in SYMBOL.findall(text)})

    def _first_line(self, batch):
        head = HEAD64 if self.x64 else HEAD32
        return head.count("\n") + len(self._externs(batch)) + len(batch) + 1 + 1

    def _source(self, batch):
        # One label line and one instruction line per shape, so an error line maps back to its shape.
        out = [HEAD64 if self.x64 else HEAD32]
        out += [f"EXTERN {s}:BYTE\n" for s in self._externs(batch)]
        out += [f"PUBLIC shp{i}\n" for i in range(len(batch))]
        out.append(f"t {SEGMENT[self.x64]}\n")
        out += [f"shp{i} LABEL NEAR\n    {text}\n" for i, (_, text, _) in enumerate(batch)]
        out.append("t ENDS\nEND\n")
        return "".join(out)

    def _compare(self, batch, obj):
        _, sections, symbols = coff.read(obj)
        index = next(i for i, s in enumerate(sections, 1) if s.name == "t")
        body = bytearray(sections[index - 1].data)
        for r in sections[index - 1].relocs:
            size = 8 if self.x64 and r.kind == 1 else 4  # IMAGE_REL_AMD64_ADDR64
            body[r.at:r.at + size] = bytes(size)
        starts = {int(s.name[3:]): s.value for s in symbols if s and s.section == index and re.fullmatch(r"shp\d+", s.name)}
        for i, (key, _, want) in enumerate(batch):
            end = starts.get(i + 1, len(body))
            self.known[key] = body[starts[i]:end] == want
