"""Encode the supplied warning for the Windows audio channel and mod data."""
from pathlib import Path
import numpy as np, soundfile as sf, io,sys
source=Path(sys.argv[1])
out=Path(__file__).parent
samples,rate=sf.read(source,always_2d=True)
assert rate==44100 and np.isfinite(samples).all() and len(samples)>rate
buf=io.BytesIO()
sf.write(buf,samples,rate,format='WAV',subtype='PCM_16')
data=buf.getvalue()
(out/'domain_audio.inc').write_text('\n'.join(','.join(map(str,data[i:i+48]))+',' for i in range(0,len(data),48)))
sf.write(out/'warning.flac',samples,rate,subtype='PCM_16')
assert np.max(np.abs(sf.read(out/'warning.flac')[0]-samples))<0.01
print('Audio',len(samples),rate,samples.shape, int(np.argmax(np.abs(samples).max(axis=1)))/rate)
