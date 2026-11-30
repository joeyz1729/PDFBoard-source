"""Check local HTML targets, candidate publication guard and offline bundle parity."""
import argparse
import hashlib
from html.parser import HTMLParser
import json
from pathlib import Path
from urllib.parse import unquote, urlsplit
import zipfile

class Page(HTMLParser):
    def __init__(self, text):
        super().__init__()
        self.ids, self.refs = set(), []
        self.feed(text)

    def handle_starttag(self, tag, attrs):
        attrs = dict(attrs)
        if 'id' in attrs:
            if attrs['id'] in self.ids:
                raise ValueError('Duplicate HTML id: '+attrs['id'])
            self.ids.add(attrs['id'])
        for key in ('src','href'):
            if key in attrs:
                self.refs.append((tag, attrs[key]))

def check(root):
    site = root / 'site'
    pages = {p.resolve(): Page(p.read_text(encoding='utf-8')) for p in site.glob('*.html')}
    count = 0
    for path, page in pages.items():
        for tag, ref in page.refs:
            url = urlsplit(ref)
            if url.scheme or url.netloc:
                if tag in ('script','img','link'):
                    raise ValueError('Remote offline dependency: '+ref)
                continue  # External availability is explicitly not claimed here.
            target = (path.parent / unquote(url.path)).resolve() if url.path else path
            if not target.is_relative_to(site.resolve()) or not target.is_file():
                raise ValueError('Missing or escaping local target: '+ref)
            if url.fragment and target in pages and unquote(url.fragment) not in pages[target].ids:
                raise ValueError('Missing anchor: '+ref)
            count += 1
    record = json.loads((root/'materials-manifest.json').read_text(encoding='utf-8'))
    with zipfile.ZipFile(root/record['Archive']) as z:
        assert z.testzip() is None
        assert len(z.namelist()) == len(record['Files'])
        for name, digest in record['Files'].items():
            data = (site/name).read_bytes()
            assert hashlib.sha256(data).hexdigest().upper() == digest, name
            assert z.read('PDFBoard-使用说明/'+name) == data, name
    text = (site/'index.html').read_text(encoding='utf-8')
    assert '{{' not in text and '尚未正式发布' in text
    if record.get('PublicDownloadConfigured'):
        assert '下载 Windows x64 试用版' in text and '开放下载：' in text
        assert '下载对应源码与构建材料' in (site/'sources.html').read_text(encoding='utf-8')
    else:
        assert '暂未开放 1.0 公共下载' in text
        assert '.zip"' not in text, 'Unconfigured candidate cannot offer downloads'
    for path in site.rglob('*'):
        if path.suffix in ('.html','.css','.js','.txt'):
            assert not path.read_bytes().startswith(b'\xef\xbb\xbf'), path
    result = {'Passed': True, 'Pages': len(pages), 'LocalReferences': count, 'FilesMatchedZIP': len(record['Files']), 'ExternalURLsLiveChecked': False}
    (root/'static-checks.json').write_text(json.dumps(result,indent=2), encoding='utf-8')
    print(json.dumps(result))

if __name__ == '__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('output', type=Path)
    check(p.parse_args().output.resolve())
