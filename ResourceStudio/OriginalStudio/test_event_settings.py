import tempfile
import unittest
from pathlib import Path
import test_native_gameplay as fixture
import native_gameplay as gameplay
import native_event_settings as climate
from native_ui import sha

ROOT=gameplay.ws.ROOT

class SettingsTests(unittest.TestCase):
    def test_progression_coverage(self):
        data=gameplay.load('settings','expTable.inc',ROOT)
        rows=gameplay.parsed('settings','expTable.inc',data)
        edit=[r for r in rows if any(f['editable'] for f in r['fields'])]
        self.assertEqual(len(edit),199)
        self.assertTrue(all(len([f for f in r['fields'] if f['editable']])==4 for r in edit))
        for r in edit:
            self.assertTrue(all(f['span'] and f['min']<=int(f['value'])<=f['max'] for f in r['fields']))
    def test_weather_catalog(self):
        d=climate.info()
        self.assertEqual([r['key'] for r in d['weather']],list(climate.KINDS))
        self.assertEqual(d['moon'],{'min':60,'max':180})
        self.assertEqual(len(d['weights']),7)
        self.assertEqual(len(d['profiles']),7)
        self.assertEqual(set(d['hashes']),set(climate.PATHS))
    def test_coordinated_moon(self):
        original=climate.read(ROOT)
        result,report=climate.patch(original,{'Moon.min':75,'Moon.max':150})
        self.assertEqual(result[climate.CLIMATE],original[climate.CLIMATE])
        self.assertNotEqual(result[climate.MOON],original[climate.MOON])
        self.assertNotEqual(result[climate.MANUAL],original[climate.MANUAL])
        self.assertEqual(climate.parse(result)[0]['moon'],{'min':75,'max':150})
        self.assertEqual(len(report),2)
    def test_weather_edit_only(self):
        original=climate.read(ROOT)
        result,report=climate.patch(original,{'Sunny.min':70,'Stormy.max':40})
        self.assertEqual(result[climate.MOON],original[climate.MOON])
        self.assertEqual(result[climate.MANUAL],original[climate.MANUAL])
        expected=original[climate.CLIMATE].replace(b'{65,45,30,30,12,25,35}',b'{70,45,30,30,12,25,35}').replace(b'{180,120,85,90,35,80,100}',b'{180,120,85,90,40,80,100}')
        self.assertEqual(result[climate.CLIMATE],expected)
        self.assertEqual(len(report),2)
    def test_invalid_edits(self):
        original=climate.read(ROOT)
        for edit in ({'Sunny.min':181},{'Stormy.max':1},{'Moon.min':True},{'Moon.max':30},{'Moon.min':60},{'Moon.factor':4},{'Moon.max':180.0},{}):
            with self.subTest(edit=edit):
                with self.assertRaises(ValueError):climate.patch(original,edit)
    def test_moon_contract_mismatch(self):
        files=climate.read(ROOT)
        files[climate.MANUAL]=files[climate.MANUAL].replace(b'%121u;',b'%120u;',1)
        with self.assertRaises(ValueError):climate.parse(files)
    def test_stale_hash(self):
        hashes=climate.info()['hashes']
        hashes[climate.MANUAL]='0'*64
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(ValueError):climate.draft({'hashes':hashes,'changes':{'Moon.min':70}},drafts=Path(tmp))
            self.assertEqual(list(Path(tmp).iterdir()),[])
    def test_actual_source_draft(self):
        before=climate.read(ROOT)
        hashes={p:sha(b) for p,b in before.items()}
        with tempfile.TemporaryDirectory() as tmp:
            draft=climate.draft({'hashes':hashes,'changes':{'Moon.min':70,'Foggy.max':90}},drafts=Path(tmp))
            self.assertEqual(climate.read(ROOT),before)
            self.assertTrue(draft['id'])
            self.assertTrue(list(Path(tmp).iterdir()))
    def test_starter_quantities(self):
        rows=gameplay.parsed('settings','jobItem.inc',gameplay.load('settings','jobItem.inc',ROOT))
        edit=[f for r in rows for f in r['fields'] if f['editable']]
        self.assertEqual(len(edit),2)
        self.assertEqual([int(f['value']) for f in edit],[3,1])
        self.assertTrue(all(f['min']==1 and f['max']==99 for f in edit))

    def test_progression_exact_patch(self):
        raw=gameplay.load('settings','expTable.inc',ROOT)
        rows=gameplay.parsed('settings','expTable.inc',raw)
        row=next(r for r in rows if all(f['editable'] for f in r['fields']))
        field=row['fields'][0]
        value=int(field['value'])+1
        changed,report=gameplay.patch('settings','expTable.inc',raw,row['id'],{field['key']:value})
        a,b=field['span']
        encoding='utf-16le' if raw[:2]==b'\xff\xfe' else 'ascii'
        self.assertEqual(changed,raw[:a]+str(value).encode(encoding)+raw[b:])
        self.assertEqual(len(report),1)
        self.assertEqual(gameplay.load('settings','expTable.inc',ROOT),raw)
        with self.assertRaises(ValueError):
            gameplay.patch('settings','expTable.inc',raw,row['id'],{field['key']:0})
    def test_starter_exact_patch(self):
        raw=gameplay.load('settings','jobItem.inc',ROOT)
        row=next(r for r in gameplay.parsed('settings','jobItem.inc',raw) if any(f['editable'] for f in r['fields']))
        field=next(f for f in row['fields'] if f['editable'])
        value=int(field['value'])+1
        changed,report=gameplay.patch('settings','jobItem.inc',raw,row['id'],{field['key']:value})
        a,b=field['span']
        encoding='utf-16le' if raw[:2]==b'\xff\xfe' else 'ascii'
        self.assertEqual(changed,raw[:a]+str(value).encode(encoding)+raw[b:])
        self.assertEqual(len(report),1)
        with self.assertRaises(ValueError):
            gameplay.patch('settings','jobItem.inc',raw,row['id'],{field['key']:100})
        self.assertEqual(gameplay.load('settings','jobItem.inc',ROOT),raw)

if __name__=='__main__':unittest.main(verbosity=2)
