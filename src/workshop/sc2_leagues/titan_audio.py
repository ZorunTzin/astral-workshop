"""Transcode the five supplied recordings for the native waveaudio channels."""
import argparse, subprocess, wave
from pathlib import Path
FILES = {
    'and-now-it-s-here-or-should-i-say-i-am.mp3': 'titan-opening.wav',
    'fineilldoitmyself.mp3': 'titan-space.wav',
    'thanos-reality-is-often-disappointing.mp3': 'titan-reality.wav',
    'gauntletuse.mp3': 'titan-gauntlet.wav',
    'i am inevitable.mp3': 'titan-defeat.wav',
}

# Fixed gains measured on the supplied clips (EBU R128). Aim near the
# opening's -17.4 LUFS, preserve >=1.5 dB of true peak headroom and
# keep the repeatable glove effect below the dialogue.
GAIN_DB = {
    'titan-opening.wav': 0.0, 'titan-space.wav': 10.0, 'titan-reality.wav': 5.0,
    'titan-gauntlet.wav': -6.5, 'titan-defeat.wav': 4.75,
}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('destination', type=Path)
    parser.add_argument('--ffmpeg', default='ffmpeg')
    args = parser.parse_args()
    args.destination.mkdir(parents=True, exist_ok=True)
    for filename, target in FILES.items():
        dest = args.destination / target
        # The supplied effect has about 1.05 seconds of silence before the hit.
        trim = ['-ss', '0.99'] if target == 'titan-gauntlet.wav' else []
        subprocess.run([args.ffmpeg, '-nostdin', '-v', 'error', '-y', '-i', str(args.source / filename),
                        *trim, '-af', f'volume={GAIN_DB[target]}dB', '-map', '0:a:0', '-vn', '-map_metadata', '-1', '-ar', '44100',
                        '-ac', '2', '-c:a', 'pcm_s16le', str(dest)], check=True)
        with wave.open(str(dest), 'rb') as sound:
            assert sound.getsampwidth() == sound.getnchannels() == 2 and sound.getframerate() == 44100
            duration = sound.getnframes() / sound.getframerate()
            assert 1 < duration < 8 and any(sound.readframes(sound.getnframes()))
            print(target, round(duration, 3), 's')

if __name__ == '__main__':
    main()
