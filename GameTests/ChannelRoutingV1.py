from pathlib import Path
import re, unittest
ROOT=Path(__file__).resolve().parents[1]
class ChannelRouting(unittest.TestCase):
 def test_config(self):
  acct=(ROOT/'Server/Program/AccountServer/AccountServer.ini').read_text(encoding='latin1')
  core=(ROOT/'Server/Program/CoreServer/CoreServer.ini').read_text(encoding='latin1')
  actual=re.findall(r'(?m)^\s*AddTail\(\s*1,\s*(\d+),\s*"(\w+)",\s*"127\.0\.0\.1",\s*1,\s*1,\s*1200,\s*([01])\s*\);',acct)
  self.assertEqual(actual,[('2','Bubble','0'),('3','Shade','0'),('1','Iblis','1')])
  blocks=[]
  for name,key,mode,file in [('Bubble',201,0,'WorldServer.Bubble.ini'),('Shade',301,0,'WorldServer.Shade.ini'),('Iblis',101,1,'WorldServer.ini')]:
   cfg=(ROOT/'Server/Resource'/file).read_text(encoding='latin1')
   self.assertEqual(int(re.search(r'(?m)^Key\s+(\d+)$',cfg)[1]),key)
   self.assertEqual(len(re.findall(r'(?m)^PK(?:\s|$)',cfg)),mode)
   self.assertEqual(len(re.findall(r'(?m)^PKCOST(?:\s|$)',cfg)),mode)
   self.assertIn('18',cfg.splitlines())
   self.assertEqual(key//100,int(next(x[0] for x in actual if x[1]==name)))
   blocks.append(re.search(r'(?m)^'+f'{key:04d}'+r'\n(\{[\s\S]*?^\})',core)[1])
  self.assertEqual(blocks[0],blocks[1]);self.assertEqual(blocks[1],blocks[2])
  self.assertEqual(len({32300+k for k in (101,201,301)}),3)
 def test_server_gate(self):
  source=(ROOT/'Source/Program/_Common/MoverAttack.cpp').read_text(encoding='latin1')
  self.assertEqual(source.count('if(!g_eLocal.GetState(EVE_PK))return HITTYPE_FAIL;'),2)
if __name__=='__main__': unittest.main()
