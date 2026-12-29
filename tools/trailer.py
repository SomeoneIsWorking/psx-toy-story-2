#!/usr/bin/env python3
"""Films the takes of the Toy Story 2 trailer (plan 0092) with psxport's `tools/port/film.py`.

    python3 tools/trailer.py                    every take, to scratch/film/takes/<name>.mov
    python3 tools/trailer.py wide_43 ...        only these takes
    python3 tools/trailer.py --list
    python3 tools/trailer.py --size 960x540 --out scratch/film/trial touch      a trial

It needs a build in build/agent, the disc (PSXPORT_TS2_DISC), ffmpeg and a display; the workspace's `ally.py run` gives
all of them. A *moment* is a place reached by a warp and some presses, saved as a state; a *take* loads its moment, so
two takes of one moment differ only in their settings. Takes with the same `pair` are filmed again until Buzz ends
where the first one's did. Moments are kept in scratch/film/moments and made again when the build refuses them.

The game's own Music volume is 0, its effects are kept.
"""

from __future__ import annotations

import argparse
import os
import socket
import subprocess
import sys
import time
from collections.abc import Mapping
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "external/psxport/tools/port"))

import film as filming  # noqa: E402
from film import Film  # noqa: E402

FILMS = ROOT / "scratch/film"
SETTINGS = {"aspect": "1", "fps60": "1", "ires": "0"}  # 16:9, 60 fps, the highest resolution
AT_START = ("aspect", "fps60", "touch_controls")  # read when the game starts: a take that changes one gets a run of its own
QUIET = {"PSXPORT_TS2_MUSIC_VOLUME": "0"}
PLAYER = 0x800B2188  # Buzz's record, his position first (game/frame/draw_motion.cpp)
PORT = 6120
ANDYS_FILM = "l01in.str"  # as the log names it
CARD = 14  # presses of Cross, a second apart, that bring a warp into the level
SETTLE = 4  # game frames between loading a moment and the first picture

Event = tuple[int, str]


@dataclass(frozen=True)
class Moment:
    level: int  # 0 is Andy's House
    prepare: tuple[Event, ...] = ()  # commands at a game frame after the arrival
    wait: int = 60  # game frames after the last of them


@dataclass(frozen=True)
class Take:
    moment: str
    pictures: int
    events: tuple[Event, ...] = ()
    settings: Mapping[str, str] = field(default_factory=dict)
    pair: str = ""
    alone: bool = False  # leaves a menu or the touch buttons up: a run of its own
    fast: bool = False  # at three times the speed, where the game shows 90 pictures a second


def hold(button: str, first: int, last: int) -> tuple[Event, ...]:
    return ((first, f"press {button}"), (last, f"release {button}"))


def taps(button: str, *at: int) -> tuple[Event, ...]:
    return tuple((when, f"tap {button} 6") for when in at)


def keys(*presses: tuple[int, str]) -> tuple[Event, ...]:
    return tuple((at, f"key {name} tap") for at, name in presses)


def look(first: int, last: int, x: int, y: int = 0) -> tuple[Event, ...]:
    """The right stick: the camera, and the aim in the first-person view."""
    return ((first, f"gamepad axis rightx {x}"), (first, f"gamepad axis righty {y}"), (last, "gamepad axis rightx 0"), (last, "gamepad axis righty 0"))


def controls(options: int, action: int) -> tuple[Event, ...]:
    """The pause menu's OPTIONS, `options` rows down, then Controls, and T for the action `action` rows down."""
    now = 70 + 18 * options
    events = [(20, "p"), *((70 + 18 * row, "down") for row in range(options)), (now + 14, "return")]
    now += 60
    events += [(now, "down"), (now + 16, "down"), (now + 32, "down"), (now + 56, "return")]
    now += 96
    events += [(now + 12 * row, "down") for row in range(action)]
    now += 12 * action
    return keys(*events, (now + 20, "return"), (now + 70, "t"))


def thumb(place: str, *at: int) -> tuple[Event, ...]:
    return tuple((when, f"touch 1 tap {place} 8") for when in at)


NARROW, FIELDS_30, NATIVE, TOUCH = {"aspect": "0"}, {"fps60": "0"}, {"ires": "1"}, {"touch_controls": "1"}
NEAR = {"PSXPORT_TS2_DISTANT_DETAIL": "0"}

HERE = ((200, "stop"),)
MOMENTS = {
    "andy": Moment(0, HERE),
    "garden": Moment(1, HERE),
    "yard": Moment(3, HERE),
    "shop": Moment(6, HERE),
    "space": Moment(7, HERE),
    "airport": Moment(13, HERE),
}

STATUS = ((4, "tap r1 6"),)  # lives and coins, at the sides of the wide picture
RUN = (*STATUS, *hold("up", 6, 350), *taps("x", 80, 104, 190, 214, 290), *taps("sq", 140, 160, 250))
TURN = (*hold("up", 6, 350), *look(60, 130, 14000), *taps("x", 150, 174), *look(190, 290, -14000), *taps("sq", 300, 320))
AIM = (*taps("l1", 10), *look(60, 130, 12000, -8000), *taps("sq", 140), *look(160, 230, -16000, 4000), *taps("sq", 235, 255), *taps("l1", 300))
DETOUR = ((10, "key f5 tap"), *hold("up", 40, 290), *taps("x", 100, 124), (300, "key f9 tap"), *hold("up", 340, 460), *taps("x", 380, 402))
# Three of its pictures are one of the take.
FAR = (*hold("up", 6, 720), *hold("left", 240, 300), *taps("x", *range(80, 700, 90)), *taps("sq", *range(130, 700, 90)))
FAST = ((2, "key 53 down"), *((round(at / 3) + 4, line) for at, line in FAR), (238, "key 53 up"))
# The buttons in a 1920x1080 picture (game/runtime/controls.cpp).
JUMP, FIRE, SPIN = "1665 822", "1684 515", "1386 847"
FINGERS = ((2, "touch 0 tap 330 780"), (30, "touch 0 down 330 780"), (34, "touch 0 move 330 730"), (38, "touch 0 move 330 550"),
           *thumb(JUMP, 90, 112), *thumb(FIRE, 170, 190), (215, "touch 2 down 1150 420"),
           *((217 + 2 * step, f"touch 2 move {1150 - 12 * step} 420") for step in range(1, 26)), (270, "touch 2 up 850 420"),
           *thumb(SPIN, 285), (322, "touch 0 up 330 550"))

TAKES = {
    # Widescreen, lives and coins at the sides
    "wide_43": Take("garden", 340, RUN, NARROW, "wide"),
    "wide_169": Take("garden", 340, RUN, pair="wide"),
    "wide2_43": Take("airport", 340, RUN, NARROW, "wide2"),
    "wide2_169": Take("airport", 340, RUN, pair="wide2"),
    "fps_30": Take("space", 340, TURN, FIELDS_30, "space"),
    "fps_60": Take("space", 340, TURN, pair="space"),
    # The original's resolution and the highest
    "sharp_native": Take("yard", 340, RUN, NATIVE, "sharp"),
    "sharp": Take("yard", 340, RUN, pair="sharp"),
    # Distant detail, off as on the original and on
    "detail_off": Take("shop", 340, RUN, NEAR, "detail"),
    "detail_on": Take("shop", 340, RUN, pair="detail"),
    "camera": Take("andy", 420, look(10, 400, 15000)),
    "aim": Take("space", 340, AIM),
    # Options from the pause menu, then a key changed
    "options": Take("garden", 580, controls(1, 10), alone=True),
    "touch": Take("garden", 330, FINGERS, TOUCH, alone=True),
    "quick": Take("andy", 470, DETOUR),
    "speed": Take("space", 240, FAST, fast=True),
    # End cards
    "end_andy": Take("andy", 420),
    "end_garden": Take("garden", 420),
    "end_airport": Take("airport", 420),
    "end_space": Take("space", 420),
}


def run_of(name: str) -> tuple[str, tuple[tuple[str, str], ...]]:
    """What two takes must share to be filmed in one run."""
    take = TAKES[name]
    return (name if take.alone else "",
            tuple((key, take.settings[key]) for key in AT_START if key in take.settings))


class Set:
    """One run."""

    ends: dict[str, str] = {}  # by pair

    def __init__(self, start: Mapping[str, str], out: Path, size: tuple[int, int]) -> None:
        self.takes = out
        self.playing = False
        self.scale = size[0] / 1920
        self.half = start.get("fps60") == "0"  # the game shows 30 pictures a second
        with socket.socket() as probe:  # another game would take the commands
            if probe.connect_ex(("127.0.0.1", PORT)) == 0:
                raise RuntimeError(f"port {PORT} is in use")
        name = "-".join(["toystory2", *(f"{key}{value}" for key, value in start.items())])
        self.film = Film(ROOT / "build/agent/bin/toystory2_port", FILMS / "runs" / name, disc=os.environ["PSXPORT_TS2_DISC"],
                         settings={**SETTINGS, **start}, size=size, port=PORT, environment=QUIET)

    def _step(self, frames: int) -> None:
        """So many game frames of a paused game."""
        end = self.film.client.frame() + frames
        if frames > 0:
            self.film.send(f"step {frames}")
        limit = time.monotonic() + 60 + frames / 10
        while self.film.client.frame() < end:
            if time.monotonic() > limit:
                raise RuntimeError(f"{frames} game frames do not end")
            time.sleep(0.005)

    def _release(self) -> None:
        for button in ("left", "right", "up", "down", "x", "o", "sq", "t", "r1", "r2", "l1", "l2"):
            self.film.send(f"release {button}")

    def _enter(self) -> None:
        """Past the level card, which waits for Cross; in the level it is a jump."""
        for _ in range(CARD):
            self.film.wait(60)
            self.film.send("tap x")

    def _new_game(self) -> None:
        """Through the films, the title and Andy's House's film. Only a level that followed a film can be quick saved (issue 0093)."""
        log = self.film.out / "run.log"
        for turn in range(200):
            if ANDYS_FILM in log.read_text(errors="replace"):
                self._enter()
                return
            self.film.send("tap x" if turn % 6 else "tap start")
            time.sleep(1.5)
        raise RuntimeError("a new game did not begin")

    def _arrive(self, level: int) -> None:
        self.film.send("play")
        if not self.playing:
            self._new_game()
            self.playing = True
            if level == 0:
                return
        if "ok" not in (reply := self.film.send(f"warp level {level}")):
            raise RuntimeError(reply)
        self._enter()

    def reach(self, name: str) -> Path:
        moment, path = MOMENTS[name], FILMS / "moments" / f"{name}.state"
        path.parent.mkdir(parents=True, exist_ok=True)
        self.film.send("pause")
        if path.exists() and "loaded" in self.film.send(f"state load {path}"):
            return path
        self._arrive(moment.level)
        self.film.send("pause")
        now = 0
        for at, command in moment.prepare:
            self._step(at - now)
            now = at
            self._release() if command == "stop" else self.film.send(command)
        self._release()
        self._step(moment.wait)
        print(f"[trailer] {name}: {self.film.send(f'state save {path}')}", flush=True)
        return path

    def _placed(self, command: str) -> str:
        """A touch given for 1920x1080, at this film's size."""
        words = command.split()
        if words[0] == "touch":
            words[3:5] = [str(round(int(word) * self.scale)) for word in words[3:5]]
        return " ".join(words)

    def _film(self, name: str, take: Take) -> Path:
        rate = 90 if take.fast else 30 if self.half else 60
        filming.FPS = rate
        events = ((0, "play"), *take.events, (take.pictures, "pause"))
        path = self.film.take(name, take.pictures * rate // 60, [(at * rate // 60, self._placed(command)) for at, command in events])
        if rate != 60:  # so that every take has 60 a second
            single = path.rename(path.with_suffix(".single.mov"))
            subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", str(single), "-vf", "fps=60", "-c:v", "libx264", "-preset",
                            "veryfast", "-crf", "8", "-pix_fmt", "yuv444p", "-c:a", "copy", str(path)], check=True)
            single.unlink()
        return path

    def take(self, name: str) -> None:
        take = TAKES[name]
        state = self.reach(take.moment)
        options = {option: value for option, value in take.settings.items() if option not in (*AT_START, "ires")}
        for _ in range(6):
            self.film.send(f"setires {take.settings.get('ires', SETTINGS['ires'])}")
            self.film.send("pause")
            for option, value in options.items():
                self.film.send(f"cvar {option} {value}")
            self.film.send(f"state load {state}")
            self._step(SETTLE)  # the picture that stood before the load is gone
            path = self._film(name, take)
            end = self.film.send(f"r {PLAYER:08X} 12")
            self._release()
            print(f"[trailer] {name}: ends at {end}", flush=True)
            if not take.pair or self.ends.setdefault(take.pair, end) == end:
                break
        else:
            print(f"[trailer] {name}: never ended where the first of its pair did", flush=True)
        for option in options:
            self.film.send(f"cvar {option}")
        path.replace(self.takes / path.name)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("takes", nargs="*")
    parser.add_argument("--list", action="store_true")
    parser.add_argument("--out", type=Path, default=FILMS / "takes")
    parser.add_argument("--size", default="1920x1080", help="a smaller one for a trial")
    options = parser.parse_args()
    wanted = options.takes or list(TAKES)
    if unknown := [name for name in wanted if name not in TAKES]:
        parser.error(f"no such take: {', '.join(unknown)}")
    if options.list:
        for name in wanted:
            print(f"{name:20} {TAKES[name].pictures / 60:4.1f} s  {TAKES[name].moment}")
        return 0
    width, height = map(int, options.size.split("x"))
    options.out.mkdir(parents=True, exist_ok=True)
    for run in sorted({run_of(name) for name in wanted}):
        _, start = run
        with (stage := Set(dict(start), options.out.resolve(), (width, height))).film:
            stage.film.wait(400)
            for name in wanted:
                if run_of(name) == run:
                    stage.take(name)
    return 0


if __name__ == "__main__":
    sys.exit(main())
