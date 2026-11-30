import copy
import importlib.util
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('materials', ROOT/'scripts/build-launch-materials.py')
materials = importlib.util.module_from_spec(spec)
spec.loader.exec_module(materials)

class DownloadStateTests(unittest.TestCase):
    def setUp(self):
        self.release=json.loads((ROOT/'site/release.json').read_text('utf-8'))

    def test_public_candidate_is_not_formal_release(self):
        content,date,status=materials.download_content(self.release)
        self.assertIn('下载 Windows x64 试用版',content)
        self.assertEqual(date,'尚未正式发布')
        self.assertEqual(status,self.release.get('candidateLabel','1.0 试用版'))

    def test_private_candidate(self):
        self.release.update(downloadUrl=None,downloadAvailableDate=None)
        self.assertIn('暂未开放',materials.download_content(self.release)[0])

    def test_invalid_public_metadata_rejected(self):
        for key,value in [('publishedDate','2026-10-23'),('downloadUrl','http://example.com/a.zip'),('sourceUrl',''),('packagingSourceUrl','http://example.com/source.zip'),('downloadAvailableDate','invalid'),('sha256','invalid'),('status','published')]:
            with self.subTest(key=key):
                r=copy.deepcopy(self.release);r[key]=value
                with self.assertRaises((ValueError,TypeError)):
                    materials.download_content(r)

if __name__=='__main__':unittest.main()
