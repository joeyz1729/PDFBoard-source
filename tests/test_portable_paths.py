import importlib.util
import json
from pathlib import Path
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('paths', ROOT/'scripts/portable_paths.py')
paths = importlib.util.module_from_spec(spec)
spec.loader.exec_module(paths)

class PortablePathTests(unittest.TestCase):
    def test_reported_name_exceeds_default_explorer_target(self):
        name = 'licenses/runtime/qt-source-reference/texts/LicenseRef-QtWebEngine-Chromium-WebEngine-Simple-Homomorphic-Encryption-Library-with-Lattices.txt'
        old_root = 'PDFBoard-1.0.0-win10-1607-compat-trial-74c3349'
        target = 'C:/Users/teacher/Downloads/PDFBoard-v1.0.0-win10-1607-compat-trial-74c3349/'
        self.assertGreaterEqual(paths.units(target+old_root+'/'+name), 260)
        with self.assertRaises(ValueError): paths.validate_names([old_root+'/'+name], 'PDFBoard')
        short = paths.TOP+'/'+paths.target_name(name)
        paths.validate_names([short], 'PDFBoard-1.0-trial-r2')
        self.assertLess(paths.units(target+short),260)

    def test_other_application_resources_are_not_renamed(self):
        name='library/applications/GeoInfo.wgt/images/Drapeaux/Afrique/Flag_of_the_Democratic_Republic_of_the_Congo.png'
        self.assertEqual(paths.target_name(name),name)
        paths.validate_names([paths.TOP+'/'+name],'PDFBoard-1.0-trial-r2')

    def test_unsafe_and_colliding_names_fail(self):
        for names in (['PDFBoard/../oops'],['/tmp/oops'],['PDFBoard/A','PDFBoard/a'],['PDFBoard/a'*30]):
            with self.subTest(names=names), self.assertRaises(ValueError): paths.validate_names(names,'PDFBoard')
        with self.assertRaises(ValueError):paths.validate_names(['PDFBoard/a'],'a'*33)

    def test_utf16_budget(self):
        self.assertEqual(paths.units('\U0001f600'),2)
        with self.assertRaises(ValueError):paths.validate_names(['PDFBoard/'+'\U0001f600'*60],'PDFBoard')

    def test_license_bytes_identifiers_references_and_idempotence(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            old='licenses/runtime/qt-source-reference/texts/LicenseRef-'+'long-'*16+'License.txt'
            text=b'Copyright original author\r\nAll license conditions remain unchanged.\r\n'
            (root/old).parent.mkdir(parents=True);(root/old).write_bytes(text)
            catalog={'texts':[{'file':'texts/'+Path(old).name,'sha256':paths.sha(text).lower()}],
                     'packages':[{'licenseConcluded':'Original-long-license-ID'}]}
            catalog['texts'].append({'file':('texts/'+Path(old).name).lower(),'sha256':paths.sha(text).lower()})
            c=root/'licenses/runtime/qt-source-reference/catalog.json';c.write_text(json.dumps(catalog),encoding='utf-8')
            (root/'THIRD-PARTY-NOTICES.txt').write_text('See licenses/runtime/qt-source-reference/catalog.json',encoding='utf-8')
            entries=paths.compact(root)
            self.assertEqual((root/paths.target_name(old)).read_bytes(),text)
            new=json.loads((root/'licenses/runtime/qt-ref/catalog.json').read_text('utf-8'))
            self.assertEqual(new['packages'],catalog['packages'])
            self.assertEqual((root/'licenses/runtime/qt-ref'/new['texts'][0]['file']).read_bytes(),text)
            self.assertIn('qt-ref/catalog.json',(root/'THIRD-PARTY-NOTICES.txt').read_text('utf-8'))
            self.assertEqual(paths.compact(root),entries)
            self.assertFalse((root/old).exists())

if __name__=='__main__':unittest.main()
