#!/usr/bin/env python3
"""Teaches the small network of src/rules/ai_mind.c, by playing rivals with it against rivals without it.

    tools/learn.py train [rounds] [games a round]    goes on from build/learn/mind.bin if it is there
    tools/learn.py test <first map> <games>          how often two with it beat two without, playing as in the game
    tools/learn.py write                             puts its numbers, as whole ones of 1024 to a one, in src/rules/ai_mind_numbers.h

Needs torch. This is proximal policy optimization: each round it plays many games in which cities now and then try
what they want a little less, a teacher who sees everything says after each choice how likely a win is, and
choices that were followed by better chances than expected become more likely. The teacher stays here.
"""
import os, subprocess, sys, time
import numpy as np, torch
import torch.nn as nn, torch.nn.functional as F

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
OUT, HEAT, JOBS = 'build/learn', 6.0, 12
MIND, TEACHER = f'{OUT}/mind.bin', f'{OUT}/teacher.pt'
os.makedirs(OUT, exist_ok=True)


def build():
    subprocess.run("/usr/bin/cc -std=gnu17 -O3 -march=native -ffast-math -w -DLEARN -Isrc -Isrc/rules -Itools "
                   f"-o {OUT}/learn tools/learn.c src/rules/*.c -lm", shell=True, check=True)
    return map(int, subprocess.check_output([f'{OUT}/learn']).split())


FACTS, CELLS, KINDS, ALL, SIZE = build()
STEP = np.dtype([('facts', 'u1', FACTS), ('all', 'u1', ALL), ('wanted', 'u1', KINDS), ('kind', 'u1'), ('turn', 'u1'), ('pad', 'u1'), ('chance', '<f4')], align=True)
assert STEP.itemsize == SIZE, (STEP.itemsize, SIZE)


class Mind(nn.Module):
    def __init__(self):
        super().__init__()
        self.a, self.b = nn.Linear(FACTS, CELLS), nn.Linear(CELLS, KINDS)
        nn.init.zeros_(self.b.weight), nn.init.zeros_(self.b.bias)

    def forward(self, x): return self.b(F.relu(self.a(x))) * 10

    def save(self, path=MIND):
        with torch.no_grad():
            np.concatenate([torch.cat([l.weight, l.bias[:, None]], 1).cpu().numpy().ravel() for l in (self.a, self.b)]).astype('<f4').tofile(path)

    def load(self, path=MIND):
        v = np.fromfile(path, '<f4')
        a, b = v[:CELLS * (FACTS + 1)].reshape(CELLS, -1), v[CELLS * (FACTS + 1):].reshape(KINDS, -1)
        with torch.no_grad():
            for l, w in ((self.a, a), (self.b, b)):
                l.weight.copy_(torch.tensor(w[:, :-1])), l.bias.copy_(torch.tensor(w[:, -1]))


def play(first, games, explore, path=MIND):
    said = subprocess.check_output([f'{OUT}/learn', path, str(first), str(games), str(int(explore)), f'{OUT}/seen', str(JOBS)]).decode().strip()
    return float(said.split()[0]), said


def read():
    steps, lengths, wins = [], [], []
    for j in range(JOBS):
        raw, at = np.fromfile(f'{OUT}/seen.{j}', 'u1'), 0
        while at < len(raw):
            n, won = raw[at:at + 8].view('<i4')
            at += 8
            steps.append(raw[at:at + n * SIZE].view(STEP))
            at += n * SIZE
            lengths.append(n), wins.append(won)
    return np.concatenate(steps), np.array(lengths), np.array(wins, 'f4')


def train(rounds, games, trust=0.97, step_kl=0.012):
    dev = 'mps' if torch.backends.mps.is_available() else 'cpu'
    mind, teacher = Mind(), nn.Sequential(nn.Linear(FACTS + ALL, 128), nn.ReLU(), nn.Linear(128, 64), nn.ReLU(), nn.Linear(64, 1))
    begun = os.path.exists(MIND)
    if begun: mind.load()
    else: mind.save()
    if begun and os.path.exists(TEACHER): teacher.load_state_dict(torch.load(TEACHER))
    mind.to(dev), teacher.to(dev)
    learn, teach = torch.optim.Adam(mind.parameters(), 1.5e-3), torch.optim.Adam(teacher.parameters(), 1e-3)
    first = int(time.time()) % 1000000 * 1000
    for r in range(rounds):
        t0 = time.time()
        rate, _ = play(first + r * games, games, True)
        steps, lengths, wins = read()
        t1 = time.time()
        facts = torch.tensor(steps['facts']).to(dev).float() / 64
        every = torch.cat([facts, torch.tensor(steps['all']).to(dev).float() / 64], 1)
        wanted = torch.tensor(steps['wanted']).to(dev)
        kind = torch.tensor(steps['kind'].astype('i8')).to(dev)
        was = torch.tensor(steps['chance']).to(dev)
        won = torch.tensor(np.repeat(wins, lengths)).to(dev)
        n, size = len(steps), 16384

        with torch.no_grad(): value = torch.sigmoid(teacher(every))[:, 0].cpu().numpy()
        # What each choice was followed by, mostly judged by the next ones: later luck says little about it.
        gain, ends = np.zeros(n, 'f4'), np.cumsum(lengths)
        last = np.zeros(n, bool)
        last[ends - 1] = True
        after = np.where(last, np.repeat(wins, lengths), np.append(value[1:], 0))
        delta, run = after - value, 0.0
        for i in range(n - 1, -1, -1):
            run = delta[i] + (0 if last[i] else trust * run)
            gain[i] = run
        gain_t = torch.tensor((gain - gain.mean()) / (gain.std() + 1e-8)).to(dev)
        moved = 0.0
        for epoch in range(6):
            order = torch.randperm(n, device=dev)
            for i in range(0, n, size):
                at = order[i:i + size]
                loss = F.binary_cross_entropy_with_logits(teacher(every[at])[:, 0], won[at])
                teach.zero_grad(), loss.backward(), teach.step()
                if (r < 2 and not begun) or moved > step_kl: continue
                wish = mind(facts[at])
                closed = wanted[at] == 255
                chance = F.log_softmax(((wanted[at].float() + wish) / HEAT).masked_fill(closed, -1e9), 1)
                now = chance.gather(1, kind[at][:, None])[:, 0]
                ratio = (now - was[at]).exp()
                gains = gain_t[at]
                goal = -torch.min(ratio * gains, ratio.clamp(0.8, 1.2) * gains).mean()
                calm = (wish.masked_fill(closed, 0) ** 2).sum(1).mean() * 2e-6          # no opinion without a reason
                learn.zero_grad(), (goal + calm).backward()
                nn.utils.clip_grad_norm_(mind.parameters(), 0.5)
                learn.step()
                moved = (was[at] - now).mean().item()
        mind.save(), torch.save({k: v.cpu() for k, v in teacher.state_dict().items()}, TEACHER)
        print(f'{r:4d} trying wins {rate * 100:.1f}%  teacher {loss.item():.3f}  moved {moved:.4f}  {n} choices  played {t1 - t0:.0f}s learned {time.time() - t1:.0f}s', flush=True)
        if r % 10 == 9:
            print('     test', play(5_000_000, 2400, False)[1], flush=True)
            os.system(f'cp {MIND} {OUT}/mind-{int(time.time())}.bin')


def write(path=MIND):
    v = np.rint(np.fromfile(path, '<f4') * 1024).astype(int)
    assert abs(v).max() < 32768, 'a number too large for two bytes'
    split = CELLS * (FACTS + 1)
    rows = lambda w: ',\n'.join('    {' + ', '.join(map(str, r)) + '}' for r in w)
    with open('src/rules/ai_mind_numbers.h', 'w') as f:
        f.write('// Written by tools/learn.py: what the network of ai_mind.c has learned, 1024 to a one. The last of each row stands alone.\n'
                f'static const int16_t MIND_IN[MIND_CELLS][MIND_FACTS + 1] = {{\n{rows(v[:split].reshape(CELLS, -1))}}};\n'
                f'static const int16_t MIND_OUT[MIND_TAUGHT][MIND_CELLS + 1] = {{\n{rows(v[split:].reshape(KINDS, -1))}}};\n')


def main():
    a = sys.argv[1:] or ['help']
    if a[0] == 'train': train(int(a[1]) if len(a) > 1 else 50, int(a[2]) if len(a) > 2 else 600)
    elif a[0] == 'test': print(play(int(a[1]), int(a[2]), False)[1])
    elif a[0] == 'write': write(*a[1:2])
    else: print(__doc__)


main()
