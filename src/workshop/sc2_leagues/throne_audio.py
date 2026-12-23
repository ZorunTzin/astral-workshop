"""Transcode the supplied Frost Throne voice lines. No retiming, fades or trimming.
python -B throne_audio.py DOWNLOADS OUTPUT [--ffmpeg path/to/ffmpeg]
"""
from pathlib import Path
import subprocess, argparse, wave
FILES={'bowtoyourmaster.mp3':'army-of-the-dead.wav',
       'frostmournehungers.mp3':'frostmourne-hungers.wav',
       'lightabandoned.mp3':'light-abandoned.wav',
       'Warriors of the Frozen Wastes, Rise - The Lich King - Hearthstone.mp3':'all-life-must-end.wav'}

def convert(downloads,out,ffmpeg):
    out.mkdir(parents=True,exist_ok=True)
    for name,target in FILES.items():
        dest=out/target
        subprocess.run([str(ffmpeg),'-nostdin','-v','error','-y','-i',str(downloads/name),
                        '-map','0:a:0','-vn','-map_metadata','-1','-ar','44100',
                        '-ac','2','-c:a','pcm_s16le',str(dest)],check=True)
        with wave.open(str(dest),'rb') as sound:
            assert sound.getsampwidth()==sound.getnchannels()==2
            duration=sound.getnframes()/sound.getframerate()
            assert duration>0
            print(name,target,round(duration,3),'sec')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('downloads',type=Path)
    p.add_argument('out',type=Path)
    p.add_argument('--ffmpeg',default='ffmpeg')
    args=p.parse_args()
    convert(args.downloads,args.out,args.ffmpeg)
