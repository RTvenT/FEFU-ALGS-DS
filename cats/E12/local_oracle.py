#!/usr/bin/env python3
"""Local SAT oracle for testing solutions to "Sudoku Through an Oracle".

Install dependency:
    pip install python-sat

Usage:
    python3 local_oracle.py test.txt -- ./solution
    python3 local_oracle.py test.txt -- python3 solution.py
    python3 local_oracle.py --sample 1 -- python3 solution.py
    python3 local_oracle.py --sample 2 --verbose -- ./solution

Built-in samples:
    1: k=2 (4x4),  MODEL
    2: k=2 (4x4),  DECISION
"""
import argparse
from pathlib import Path
import subprocess
import sys
import time

MAX_VAR = 1_000_000
MAX_LITERALS = 8_000_000

BUILTIN_SAMPLES = {
    1: (
        "MODEL\n"
        "2\n"
        "0 0 3 4\n"
        "3 4 1 2\n"
        "2 1 4 3\n"
        "4 3 2 1\n"
    ),
    2: (
        "DECISION\n"
        "2\n"
        "0 0 3 4\n"
        "4 3 1 2\n"
        "1 2 4 3\n"
        "3 4 2 1\n"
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

    def _refill(self):
        if self.eof:
            return False
        chunk = self.stream.read1(65536) if hasattr(self.stream, "read1") else self.stream.read(65536)
        if not chunk:
            self.eof = True
            return False
        self.buf = chunk
        self.pos = 0
        return True

    def token(self):
        out = bytearray()
        while True:
            while self.pos < len(self.buf) and self.buf[self.pos] <= 32:
                self.pos += 1
            if self.pos < len(self.buf):
                break
            if not self._refill():
                return None
        while True:
            start = self.pos
            while self.pos < len(self.buf) and self.buf[self.pos] > 32:
                self.pos += 1
            out.extend(self.buf[start:self.pos])
            if self.pos < len(self.buf):
                break
            if not self._refill():
                break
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
    mode = tokens[0]
    if mode not in ("MODEL", "DECISION"):
        sys.exit(f"Error: bad mode {mode!r} (expected MODEL or DECISION).")
    k = int(tokens[1])
    if not (2 <= k <= 6):
        sys.exit(f"Error: bad box size k={k} (expected 2..6).")
    n = k * k
    if len(tokens) != 2 + n * n:
        sys.exit(f"Error: expected {n * n} grid numbers, got {len(tokens) - 2}.")
    grid = [int(x) for x in tokens[2:]]
    for x in grid:
        if not (0 <= x <= n):
            sys.exit(f"Error: cell value {x} out of range 0..{n}.")
    conflicts = 100_000
    max_queries = 100 if mode == "MODEL" else 20_000
    return mode, k, n, grid, conflicts, max_queries


def verify_sudoku(k, n, given, ans):
    for i, val in enumerate(ans):
        r, c = divmod(i, n)
        if not (1 <= val <= n):
            raise ProtocolError("WA", f"cell ({r + 1}, {c + 1}) holds {val}")
        if given[i] and given[i] != val:
            raise ProtocolError("WA", f"given cell ({r + 1}, {c + 1}) was changed from {given[i]} to {val}")
    expected = set(range(1, n + 1))
    for r in range(n):
        row = ans[r * n:(r + 1) * n]
        if set(row) != expected:
            raise ProtocolError("WA", f"row {r + 1} does not contain 1..{n} exactly once")
    for c in range(n):
        col = [ans[r * n + c] for r in range(n)]
        if set(col) != expected:
            raise ProtocolError("WA", f"column {c + 1} does not contain 1..{n} exactly once")
    for br in range(0, n, k):
        for bc in range(0, n, k):
            box = [ans[(br + dr) * n + (bc + dc)] for dr in range(k) for dc in range(k)]
            if set(box) != expected:
                box_idx = (br // k) * k + (bc // k) + 1
                raise ProtocolError("WA", f"box {box_idx} does not contain 1..{n} exactly once")


def run_dialogue(test_text, cmd, verbose=False):
    mode, k, n, given, conflicts, max_queries = parse_test(test_text)
    solver, solver_name = make_solver()
    if verbose:
        print(f"[oracle] solver={solver_name} mode={mode} k={k} C={conflicts} Q={max_queries}", file=sys.stderr)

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
                if queries > max_queries:
                    raise ProtocolError("WA", f"more than {max_queries} solve queries")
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
                solver.conf_budget(conflicts)
                res = solver.solve_limited(assumptions=assumptions, expect_interrupt=True)
                if res is True:
                    send_line("SAT")
                    if mode == "MODEL":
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
                    raise ProtocolError("WA", f"conflict budget exceeded ({conflicts} conflicts)")
            elif tok == "ans":
                ans = [reader.integer("an answer cell") for _ in range(n * n)]
                verify_sudoku(k, n, given, ans)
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
        description="Local SAT oracle for Sudoku Through an Oracle.",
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