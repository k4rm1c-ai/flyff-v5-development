"""Focused regression for the previously missed starter inventory migration."""
import unittest
from starter119 import convert,verify
from migrate_inventory88 import _encode,NULL_ID

def starter(sex):
    f=list(range(42))+[NULL_ID]*26;r=f.copy()
    ids=[502,506,510,20] if sex==0 else [504,508,512,20]
    equip=[NULL_ID]*26
    for i,part in enumerate((2,4,5,10)):
        physical=42+i;logical=42+part
        f[i]=physical;r[physical]=i
        f[logical]=i;r[i]=logical;equip[part]=ids[i]
    return {'kind':'template','key':str(sex),'inventory':''.join(f'{i},{item},0,0,,1,0,9000000,0,0,0,{-1001-i},0,0,0,0/' for i,item in enumerate(ids))+'$','index':_encode(f),'object_index':_encode(r),'equipment':_encode(equip)}
class TestStarter119(unittest.TestCase):
    def test_both_templates(self):
        for sex in (0,1):
            old=starter(sex);new=convert(old)
            self.assertEqual(new['inventory'],old['inventory'])
            self.assertEqual([new[k].count('/') for k in ('index','object_index','equipment')],[119,119,31])
            self.assertEqual(convert(new),new)
            verify(new,119,31)
    def test_malformed_layout(self):
        old=starter(0)
        for patch in ({'index':old['index'][:-1]+'0/$'},{'object_index':old['object_index'].replace('44/','45/',1)},{'equipment':old['equipment'].replace('502/','504/',1)},{'inventory':old['inventory'].replace('0,502,','99,502,',1)}):
            with self.assertRaises(ValueError):convert({**old,**patch})
    def test_spaced_name_and_serials_preserved(self):
        old={**starter(0),'kind':'player','key':'000005','name':'The Frost','inventory':starter(0)['inventory'].replace('-1001,','4000020,')}
        new=convert(old)
        self.assertEqual(new['name'],old['name'])
        self.assertEqual(new['inventory'],old['inventory'])
if __name__=='__main__':unittest.main(verbosity=2)
