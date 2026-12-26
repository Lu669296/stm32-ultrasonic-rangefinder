import urllib.request,json,hashlib,zipfile,io
from pathlib import Path
dest=Path(__file__).parent/'testdeps';dest.mkdir(exist_ok=True)
for name in ['unicorn','pyelftools']:
    suffix='/0.31/json' if name=='pyelftools' else '/json'
    with urllib.request.urlopen('https://pypi.org/pypi/'+name+suffix,timeout=30) as r: info=json.load(r)
    candidates=[f for f in info['urls'] if f['filename'].endswith('.whl') and ('cp37-abi3-win_amd64' in f['filename'] if name=='unicorn' else 'none-any' in f['filename'])]
    f=candidates[0]
    with urllib.request.urlopen(f['url'],timeout=45) as r:data=r.read()
    assert hashlib.sha256(data).hexdigest()==f['digests']['sha256']
    with zipfile.ZipFile(io.BytesIO(data)) as z:z.extractall(dest)
    print(name,info['info']['version'],'verified')
