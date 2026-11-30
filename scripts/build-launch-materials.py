"""Build an offline-capable site and teacher ZIP. Never modifies a product package."""
import argparse
import datetime as dt
import hashlib
import html
import json
from pathlib import Path
import re
import shutil
import subprocess
from urllib.parse import urlparse
import zipfile

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'site'


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def download_content(release):
    if release['status'] not in ('candidate', 'published'):
        raise ValueError('Unknown release status')
    if release['status'] == 'candidate':
        if release['publishedDate']:
            raise ValueError('Candidate cannot claim a formal publication date')
        date, status = '尚未正式发布', release.get('candidateLabel', '1.0 试用版')
        if release['downloadUrl']:
            dt.date.fromisoformat(release['downloadAvailableDate'])
            keys = ['downloadUrl', 'sourceUrl', 'sourceSupplementUrl', 'checksumsUrl']
            if release.get('packagingSourceUrl'):
                keys.append('packagingSourceUrl')
            for key in keys:
                url = urlparse(release[key])
                if url.scheme != 'https' or not url.netloc or url.username or url.password:
                    raise ValueError('Public downloads must use HTTPS without credentials')
            if not re.fullmatch(r'[0-9A-Fa-f]{64}', release['sha256']):
                raise ValueError('Invalid product hash')
            link = html.escape(release['downloadUrl'], quote=True)
            sums = html.escape(release['checksumsUrl'], quote=True)
            download = (f'<p><a class="button" href="{link}">下载 Windows x64 试用版</a></p>'
                        '<p>正在收集课堂试用反馈，尚未正式发布。下载后请完整解压，再运行 PDFBoard.exe。</p>'
                        f'<p>开放下载：{html.escape(release["downloadAvailableDate"])} · '
                        f'<a href="{sums}">SHA256 校验文件</a> · <a href="sources.html">对应源码与许可</a></p>')
        else:
            if release.get('downloadAvailableDate'):
                raise ValueError('Download date requires a download URL')
            download = '<p><strong>候选试用中，暂未开放 1.0 公共下载。</strong></p><p>已参加学校试用的老师，请使用维护者发到群里的完整包。</p>'
    else:
        dt.date.fromisoformat(release['publishedDate'])
        if urlparse(release['downloadUrl']).scheme != 'https':
            raise ValueError('Published download must use HTTPS')
        # Publication also requires human review of teacher text, not just toggling metadata.
        raise ValueError('Publication is not enabled by this local preparation tool; review content and authorize deployment first')
    return download, date, status


def build(output):
    release = json.loads((SOURCE / 'release.json').read_text(encoding='utf-8'))
    download, date, status = download_content(release)
    output.mkdir(parents=True, exist_ok=False)
    site = output / 'site'
    shutil.copytree(SOURCE, site, ignore=shutil.ignore_patterns('*.template.html', '*.md', 'release.json'))
    values = {
        'VERSION': release['version'], 'STATUS': status, 'SIZE': f"{release['bytes'] / 1024 / 1024:.1f} MiB（候选完整包）",
        'DATE': date, 'DOWNLOAD': download, 'PREVIOUS_URL': release['previousReleaseUrl'],
        'REPOSITORY_URL': release['repositoryUrl'],
    }
    page = (SOURCE / 'index.template.html').read_text(encoding='utf-8')
    for key, value in values.items():
        page = page.replace('{{' + key + '}}', value if key == 'DOWNLOAD' else html.escape(value, quote=True))
    if re.search(r'\{\{\w+\}\}', page):
        raise ValueError('Unresolved template placeholder')
    (site / 'index.html').write_text(page, encoding='utf-8')
    sources = (site / 'sources.html').read_text(encoding='utf-8')
    links = ''
    if release['downloadUrl']:
        packaging = (f'<li><a href="{html.escape(release["packagingSourceUrl"], quote=True)}">下载本次打包修订源码</a>（程序源码与上一包相同）</li>'
                     if release.get('packagingSourceUrl') else '')
        links = ('<section><h2>本次试用版源码</h2><ul>'
                 f'<li><a href="{html.escape(release["sourceUrl"], quote=True)}">下载对应源码与构建材料</a></li>'
                 + packaging +
                 f'<li><a href="{html.escape(release["sourceSupplementUrl"], quote=True)}">下载 Qt 源码补充资料</a></li></ul>'
                 '<p>软件包内保留许可证和第三方声明。运行库来源的进一步核查暂缓，现有资料不代表完整许可核查已经完成。</p></section>')
    (site / 'sources.html').write_text(sources.replace('<!-- DOWNLOAD_SOURCES -->', links), encoding='utf-8')
    legal = site / 'legal'
    legal.mkdir()
    for src, dst in [('LICENSE','LICENSE.txt'),('COPYRIGHT','COPYRIGHT.txt'),('THIRD-PARTY.md','THIRD-PARTY.md'),('resources/pdfboard/SOURCE.md','ICON-SOURCE.md'),('resources/pdfboard/LICENSE','ICON-LICENSE.txt')]:
        shutil.copy2(ROOT / src, legal / dst)
    (site / '离线阅读.txt').write_text('PDFBoard 教师材料（不含软件程序）\n完整解压本目录，双击 guide.html 阅读；试用表为 trial.html。\nindex.html 为网站本地预览。无需联网或安装依赖即可阅读教程。外部源码和历史发布链接需要联网。\n', encoding='utf-8')
    archive = output / 'PDFBoard-1.0-teacher-materials-local.zip'
    with zipfile.ZipFile(archive, 'x', zipfile.ZIP_DEFLATED) as z:
        for file in sorted(site.rglob('*')):
            if file.is_file():
                z.write(file, Path('PDFBoard-使用说明') / file.relative_to(site))
    record = {
        'CreatedUTC': dt.datetime.now(dt.timezone.utc).isoformat(),
        'SourceCommit': subprocess.check_output(['git','rev-parse','HEAD'], cwd=ROOT, text=True).strip(),
        'SourceDirty': bool(subprocess.check_output(['git','status','--porcelain'], cwd=ROOT, text=True).strip()),
        'ProductSourceCommit': release['sourceCommit'], 'ProductZIPUnchanged': release['sha256'],
        'Published': False, 'PublicDownloadConfigured': bool(release['downloadUrl']),
        'ProductStatus': release['status'], 'ContainsApplication': False, 'Archive': archive.name, 'ArchiveSHA256': sha(archive),
        'Files': {p.relative_to(site).as_posix(): sha(p) for p in sorted(site.rglob('*')) if p.is_file()},
        'Inputs': {p.relative_to(ROOT).as_posix(): sha(p) for p in sorted(SOURCE.rglob('*')) if p.is_file()},
    }
    (output / 'materials-manifest.json').write_text(json.dumps(record, ensure_ascii=False, indent=2), encoding='utf-8')
    print(json.dumps({'Site': str(site), 'ZIP': str(archive), 'SHA256': record['ArchiveSHA256']}, ensure_ascii=False))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, required=True, help='New directory; existing directories are rejected')
    build(parser.parse_args().output.resolve())
