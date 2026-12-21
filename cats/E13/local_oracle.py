#!/usr/bin/env python3
"""Local SAT oracle for testing solutions to "Numberlink Through an Oracle".

Install dependency:
    pip install python-sat

Usage:
    python3 local_oracle.py test.txt -- ./solution
    python3 local_oracle.py test.txt -- python3 solution.py
    python3 local_oracle.py --sample 1 -- python3 solution.py
    python3 local_oracle.py --sample 2 --verbose -- ./solution

Built-in samples:
    1: 3x4 (sample from statement)
    2: 6x6 (test 2)
"""
import argparse
from pathlib import Path
import subprocess
import sys
import time

MAX_VAR = 1_000_000
MAX_LITERALS = 8_000_000
CONFLICT_BUDGET = 200_000
MAX_QUERIES = 1_000

BUILTIN_SAMPLES = {
    1: (
        "3 4\n"
        "1 0 0 1\n"
        "2 0 0 3\n"
        "2 0 0 3\n"
    ),
    2: (
        "6 6\n"
        "3 0 7 0 0 7\n"
        "0 0 0 3 5 2\n"
        "0 0 0 4 0 0\n"
        "6 6 4 0 5 0\n"
        "0 0 2 0 0 0\n"
        "1 0 0 0 0 1\n"
    ),
}


def make_solver():
    try:
        from pysat.solvers import Solver
    except ImportError:
        sys.exit("Error: python-sat is not installed. Run: pip install python-sat")

    for name in ("cadical195", "cadical153", "cadical103", "glucose4", "minisat22"):
        try:
            return Solver(name=name), name
        except Exception:
            continue
    sys.exit("Error: could not initialize any SAT solver from python-sat.")


class TokenReader:
    """Streaming whitespace-separated token reader over a binary pipe."""

    def __init__(self, stream):
        self.stream = stream
        self.buf = b""
        self.pos = 0
        self.eof = False

    def _get_byte(self):
        if self.pos >= len(self.buf):
            if self.eof:
                return -1
            chunk = self.stream.read1(65536) if hasattr(self.stream, "read1") else self.stream.read(1)
            if not chunk:
                self.eof = True
                return -1
            self.buf = chunk
            self.pos = 0
        b = self.buf[self.pos]
        self.pos += 1
        return b

    def token(self):
        b = self._get_byte()
        while b != -1 and b in (9, 10, 11, 12, 13, 32):
            b = self._get_byte()
        if b == -1:
            return None
        out = bytearray()
        while b != -1 and b not in (9, 10, 11, 12, 13, 32):
            out.append(b)
            b = self._get_byte()
        return out.decode("ascii", errors="replace")

    def integer(self, what):
        tok = self.token()
        if tok is None:
            raise ProtocolError("PE", f"unexpected end of output while reading {what}")
        try:
            return int(tok)
        except ValueError:
            raise ProtocolError("PE", f"expected an integer for {what}, got {tok[:20]!r}")


class ProtocolError(Exception):
    def __init__(self, verdict, message):
        super().__init__(message)
        self.verdict = verdict
        self.message = message


def parse_test(text):
    tokens = text.split()
    if len(tokens) < 2:
        sys.exit("Error: test file is too short.")
    h, w = int(tokens[0]), int(tokens[1])
    if h < 1 or w < 1 or h * w > 1_000_000:
        sys.exit(f"Error: bad grid size {h}x{w}.")
    if len(tokens) != 2 + h * w:
        sys.exit(f"Error: expected {h * w} grid numbers, got {len(tokens) - 2}.")
    grid = [int(x) for x in tokens[2:]]
    if any(x < 0 for x in grid):
        sys.exit("Error: negative value in grid.")
    return h, w, grid


def verify_numberlink(h, w, grid, masks):
    cells = h * w
    dr = (-1, 1, 0, 0)
    dc = (0, 0, -1, 1)
    opp = (1, 0, 3, 2)

    def where(i):
        return f"row {i // w + 1} column {i % w + 1}"

    def step(i, d):
        r2, c2 = i // w + dr[d], i % w + dc[d]
        return r2 * w + c2 if 0 <= r2 < h and 0 <= c2 < w else -1

    for i, m in enumerate(masks):
        if not (0 <= m <= 15):
            raise ProtocolError("WA", f"mask {m} at {where(i)} is not in 0..15")
    for i, m in enumerate(masks):
        for d in range(4):
            if not (m >> d & 1):
                continue
            j = step(i, d)
            if j < 0:
                raise ProtocolError("WA", f"pipe at {where(i)} leaves the grid")
            if not (masks[j] >> opp[d] & 1):
                raise ProtocolError("WA", f"pipe from {where(i)} is not matched by {where(j)}")
        deg = m.bit_count()
        need = 1 if grid[i] else 2
        if deg != need:
            raise ProtocolError("WA", f"{where(i)} has {deg} connections, expected {need}")

    seen = [False] * cells
    for i in range(cells):
        if not grid[i] or seen[i]:
            continue
        prev, cur = -1, i
        seen[cur] = True
        while True:
            nxt = -1
            for d in range(4):
                if masks[cur] >> d & 1:
                    j = step(cur, d)
                    if j != prev:
                        nxt = j
                        break
            if nxt < 0:
                break
            prev, cur = cur, nxt
            seen[cur] = True
            if grid[cur]:
                break
        if grid[cur] != grid[i] or cur == i:
            raise ProtocolError(
                "WA",
                f"the path from endpoint at {where(i)} (colour {grid[i]}) "
                f"ends at {where(cur)} (colour {grid[cur]})",
            )
    for i in range(cells):
        if not seen[i]:
            raise ProtocolError("WA", f"{where(i)} lies on a closed loop, not on a path between endpoints")


def run_dialogue(test_text, cmd, verbose=False):
    h, w, grid = parse_test(test_text)
    solver, solver_name = make_solver()
    if verbose:
        print(f"[oracle] solver={solver_name} size={h}x{w} C={CONFLICT_BUDGET} Q={MAX_QUERIES}", file=sys.stderr)

    t0 = time.monotonic()
    proc = subprocess.Popen(
        cmd,
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        bufsize=0,
    )

    def send_line(line):
        if verbose:
            shown = line if len(line) <= 120 else line[:117] + "..."
            print(f"[oracle -> sol] {shown}", file=sys.stderr)
        try:
            proc.stdin.write((line + "\n").encode("ascii"))
            proc.stdin.flush()
        except BrokenPipeError:
            pass

    verdict, message = "OK", ""
    max_var = 0
    literals = 0
    clauses = 0
    queries = 0

    try:
        payload = test_text if test_text.endswith("\n") else test_text + "\n"
        proc.stdin.write(payload.encode("ascii"))
        proc.stdin.flush()

        reader = TokenReader(proc.stdout)
        while True:
            tok = reader.token()
            if tok is None:
                raise ProtocolError("WA", "the solution stopped without an answer (no 'ans')")
            if tok == "a":
                clause = []
                while True:
                    lit = reader.integer("a clause literal")
                    if lit == 0:
                        break
                    if lit < -MAX_VAR or lit > MAX_VAR:
                        raise ProtocolError("WA", f"variable index exceeds {MAX_VAR}")
                    literals += 1
                    if literals > MAX_LITERALS:
                        raise ProtocolError("WA", f"formula exceeds {MAX_LITERALS} literals")
                    v = abs(lit)
                    if v > max_var:
                        max_var = v
                    clause.append(lit)
                solver.add_clause(clause)
                clauses += 1
            elif tok == "s":
                queries += 1
                if queries > MAX_QUERIES:
                    raise ProtocolError("WA", f"more than {MAX_QUERIES} solve queries")
                assumptions = []
                while True:
                    lit = reader.integer("an assumption")
                    if lit == 0:
                        break
                    if lit < -MAX_VAR or lit > MAX_VAR:
                        raise ProtocolError("WA", f"variable index exceeds {MAX_VAR}")
                    v = abs(lit)
                    if v > max_var:
                        max_var = v
                    assumptions.append(lit)
                if verbose:
                    shown = " ".join(map(str, assumptions[:10]))
                    if len(assumptions) > 10:
                        shown += " ..."
                    print(f"[sol -> oracle] s {shown} 0 (query #{queries})", file=sys.stderr)
                solver.conf_budget(CONFLICT_BUDGET)
                res = solver.solve_limited(assumptions=assumptions, expect_interrupt=True)
                if res is True:
                    send_line("SAT")
                    model = solver.get_model() or []
                    bits = ["0"] * max_var
                    for lit in model:
                        v = abs(lit)
                        if 1 <= v <= max_var and lit > 0:
                            bits[v - 1] = "1"
                    send_line("".join(bits))
                elif res is False:
                    send_line("UNSAT")
                else:
                    raise ProtocolError("WA", f"conflict budget exceeded ({CONFLICT_BUDGET} conflicts)")
            elif tok == "ans":
                masks = [reader.integer("a cell mask") for _ in range(h * w)]
                verify_numberlink(h, w, grid, masks)
                extra = reader.token()
                if extra is not None:
                    raise ProtocolError("PE", f"extra output after the answer: {extra[:20]!r}")
                message = f"queries={queries} clauses={clauses} literals={literals} vars={max_var}"
                break
            else:
                raise ProtocolError("PE", f"unknown command {tok[:20]!r} (expected a, s or ans)")
    except ProtocolError as err:
        verdict, message = err.verdict, err.message
    finally:
        solver.delete()
        try:
            proc.stdin.close()
        except Exception:
            pass
        try:
            proc.stdout.close()
        except Exception:
            pass
        ret = proc.wait(timeout=5) if proc.poll() is None else proc.returncode

    elapsed = time.monotonic() - t0
    if verdict == "OK" and ret != 0:
        verdict = "RE"
        message = f"non-zero exit code {ret} ({message})"
    print(f"{verdict}: {message} [{elapsed:.2f}s]")
    return 0 if verdict == "OK" else 1


def main():
    argv = sys.argv[1:]
    if "--" in argv:
        sep = argv.index("--")
        oracle_args, cmd = argv[:sep], argv[sep + 1:]
    else:
        oracle_args, cmd = argv, []

    parser = argparse.ArgumentParser(
        description="Local SAT oracle for Numberlink Through an Oracle.",
        epilog="Example: python3 local_oracle.py --sample 1 -- python3 solution.py",
    )
    parser.add_argument("test", nargs="?", help="Path to a test file (omit when using --sample).")
    parser.add_argument("--sample", type=int, choices=sorted(BUILTIN_SAMPLES), help="Run a built-in sample test (1..2).")
    parser.add_argument("-v", "--verbose", action="store_true", help="Print queries and replies to stderr.")

    args = parser.parse_args(oracle_args)
    if not cmd:
        parser.error("provide the solution command after '--', e.g.: -- python3 solution.py")

    if args.sample is not None:
        test_text = BUILTIN_SAMPLES[args.sample]
    elif args.test is not None:
        test_text = Path(args.test).read_text(encoding="utf-8")
    else:
        parser.error("specify either a test file path or --sample N")

    sys.exit(run_dialogue(test_text, cmd, verbose=args.verbose))


if __name__ == "__main__":
    main()