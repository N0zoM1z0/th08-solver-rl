"""Worker pool: starts environment workers (build/rel/th08_worker), sends each
a collect command and returns every worker's record stream (protocol.py)."""
import os
import select
import subprocess
from pathlib import Path

import numpy as np

from . import protocol as P


class WorkerError(RuntimeError):
    pass


class Worker:
    def __init__(self, binary: Path, dat: Path, work_dir: Path, weights_dir: Path, *, worker: int, capacity: int,
                 seed: int, difficulty: int, shot: int, stage: int, stages: int, decision_frames: int,
                 max_frames: int, rewinds: int = 0, snapshot_every: int = 240, snapshots: int = 3,
                 danger_scale: float = 6.0, start_stages=(), spell_damage_scale: float = 1.0, shield: int = 0,
                 anti_trap: bool = False, shield_margin: float = 0.0):
        self.worker = worker
        self.dir = work_dir / f"worker-{worker:02d}"
        self.dir.mkdir(parents=True, exist_ok=True)
        self.shm_path = self.dir / "records.shm"
        cmd_r, cmd_w = os.pipe()
        msg_r, msg_w = os.pipe()
        args = [str(binary), "--dat", str(dat), "--fd-in", str(cmd_r), "--fd-out", str(msg_w),
                "--shm", str(self.shm_path), "--capacity", str(capacity), "--weights-dir", str(weights_dir),
                "--worker", str(worker), "--seed", str(seed), "--difficulty", str(difficulty), "--shot", str(shot),
                "--stage", str(stage), "--stages", str(stages), "--decision-frames", str(decision_frames),
                "--max-frames", str(max_frames), "--rewinds", str(rewinds), "--snapshot-every",
                str(snapshot_every), "--snapshots", str(snapshots), "--danger-scale", str(danger_scale)]
        args += ["--spell-damage-scale", str(spell_damage_scale)]
        if shield:
            args += ["--shield", str(shield)]
        if anti_trap:
            args += ["--anti-trap", "1"]
        if shield_margin:
            args += ["--shield-margin", str(shield_margin)]
        if start_stages:
            args += ["--start-stages", ",".join(str(int(s)) for s in start_stages)]
        self.log = open(self.dir / "worker.log", "ab")
        # The game writes th08.cfg and score.dat into its working directory.
        self.proc = subprocess.Popen(args, pass_fds=(cmd_r, msg_w), stdin=subprocess.DEVNULL, stdout=self.log,
                                     stderr=self.log, cwd=self.dir)
        os.close(cmd_r)
        os.close(msg_w)
        self.cmd_fd, self.msg_fd = cmd_w, msg_r
        self._buf = b""
        hello = self.read_msg(timeout=60)
        if (hello[0] != P.PROTO_MAGIC or hello[1] != P.MSG_HELLO or hello[2] != P.PROTO_VERSION
                or hello[3] != P.OBS_DIM or hello[4] != P.N_ACTIONS or hello[5] != P.RECORD.itemsize):
            raise WorkerError(f"worker {worker}: protocol mismatch {hello}")
        size = P.SHM_HEADER.itemsize + capacity * P.RECORD.itemsize
        self.mem = np.memmap(self.shm_path, dtype=np.uint8, mode="r", shape=(size,))
        self.header = self.mem[:P.SHM_HEADER.itemsize].view(P.SHM_HEADER)
        self.records = self.mem[P.SHM_HEADER.itemsize:].view(P.RECORD)

    def read_msg(self, timeout=None):
        need = P.WORKER_MSG.size
        while len(self._buf) < need:
            if timeout is not None:
                ready, _, _ = select.select([self.msg_fd], [], [], timeout)
                if not ready:
                    raise WorkerError(f"worker {self.worker}: no message within {timeout} s ({self.dir}/worker.log)")
            chunk = os.read(self.msg_fd, 4096)
            if not chunk:
                raise WorkerError(f"worker {self.worker} exited with {self.proc.poll()} ({self.dir}/worker.log)")
            self._buf += chunk
        msg, self._buf = self._buf[:need], self._buf[need:]
        return P.WORKER_MSG.unpack(msg)

    def send(self, data: bytes):
        os.write(self.cmd_fd, data)

    def close(self):
        try:
            self.send(P.pack_quit())
        except OSError:
            pass
        for fd in (self.cmd_fd, self.msg_fd):
            try:
                os.close(fd)
            except OSError:
                pass
        try:
            self.proc.wait(timeout=10)
        except subprocess.TimeoutExpired:
            self.proc.kill()
            self.proc.wait()
        self.log.close()


class WorkerPool:
    def __init__(self, n: int, **kwargs):
        self.workers = []
        try:
            for i in range(n):
                self.workers.append(Worker(worker=i, **kwargs))
        except Exception:
            self.close()
            raise

    def collect(self, weights_version: int, steps: int, greedy: bool = False, timeout: float = 1800):
        """Each worker takes `steps` actions; returns a copy of each one's records."""
        for w in self.workers:
            w.send(P.pack_collect(weights_version, steps, greedy))
        out = []
        for w in self.workers:
            magic, typ, _, _, _, _, n, _ = w.read_msg(timeout=timeout)
            if magic != P.PROTO_MAGIC or typ != P.MSG_DONE:
                raise WorkerError(f"worker {w.worker}: unexpected message")
            out.append(np.array(w.records[:n]))
        return out

    def close(self):
        for w in self.workers:
            w.close()
        self.workers = []
