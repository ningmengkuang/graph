import subprocess, sys, time, os

MV = r'F:\school\course\problemsolving\3\matching\implementation\mv.exe'

def run(v, path, timeout=180):
    data = open(path, 'rb').read()
    t0 = time.time()
    try:
        r = subprocess.run([MV, str(v)], input=data, capture_output=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        return 'TIMEOUT', time.time() - t0, ''
    wall = time.time() - t0
    card = r.stdout.split()[:1]
    err = r.stderr.decode().strip().splitlines()[-1] if r.stderr.strip() else ''
    return (card[0].decode() if card else 'none'), wall, err

if __name__ == '__main__':
    path = sys.argv[1]
    variants = [int(x) for x in (sys.argv[2].split(',') if len(sys.argv) > 2 else ['0', '1', '2', '3'])]
    to = int(sys.argv[3]) if len(sys.argv) > 3 else 180
    print('file', path, os.path.getsize(path), 'bytes')
    for v in variants:
        card, wall, err = run(v, path, to)
        print('v%d card=%s wall=%.1fs %s' % (v, card, wall, err), flush=True)
