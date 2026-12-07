"""Native V5 bounds, revival mode and distance fixture; verify source wiring."""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import subprocess,argparse,hashlib
ROOT=Path(__file__).resolve().parent.parent
SRC=ROOT/'Source/Program'
if not SRC.is_dir():SRC=ROOT/'GameSource/Program'
FIXTURE=r"""
#include <cstdio>
#include <limits>
#include "WorldPositionV1.h"
unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(){
 using namespace WorldPositionV1;
 const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
 CHECK(Finite(0,0,0));CHECK(!Finite(nan,0,0));CHECK(!Finite(0,inf,0));CHECK(!Finite(0,0,-inf));
 CHECK(!InBounds(-.01f,1,2,3,128,4,4));CHECK(!InBounds(1,-.01f,2,3,128,4,4));
 CHECK(!InBounds(inf,1,2,3,128,4,4));CHECK(!InBounds(1,nan,2,3,128,4,4));
 CHECK(!InBounds(3e30f,1,2,3,128,4,4));
 CHECK(InBounds(0,0,2,3,128,4,4));CHECK(InBounds(1019.99f,1531.99f,2,3,128,4,4));
 CHECK(!InBounds(1020,1,2,3,128,4,4));CHECK(!InBounds(1,1532,2,3,128,4,4));
 CHECK(InBounds(1023.99f,1535.99f,2,3,128,4,0));
 CHECK(!InBounds(1024,1,2,3,128,4,0));
 CHECK(!InBounds(0,0,0,3,128,4,0));CHECK(!InBounds(0,0,2,3,128,0,0));
 for(int x=-20;x<=2070;x+=2)for(int z=-20;z<=3090;z+=3)
   CHECK(InBounds((float)x/2,(float)z/2,2,3,128,4,4)==(x>=0&&x<2040&&z>=0&&z<3064));
 CHECK(ValidSaveLocation(2,1,10,3));CHECK(!ValidSaveLocation(0,1,10,3));
 CHECK(!ValidSaveLocation(UINT32_MAX,1,10,3));CHECK(!ValidSaveLocation(2,-.1f,10,3));CHECK(!ValidSaveLocation(2,1,nan,3));
 CHECK(RevivalMode(false,false)&&RevivalMode(true,true)&&!RevivalMode(true,false)&&!RevivalMode(false,true));
 CHECK(ValidRange(0)&&ValidRange(20)&&!ValidRange(-1)&&!ValidRange(nan)&&!ValidRange(inf));
 CHECK(DistanceSquared(0,0,0,3,4,12)==169);
 CHECK(DistanceSquared(0,0,0,80000,0,80000)==12800000000.0);
 printf("PASS %u checks: actual position/terrain bounds, finite coordinates, revival filtering and distance\n",checks);
}
"""
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
 args=p.parse_args()
 def read(n):return (SRC/n).read_text(encoding='latin1')
 for name in ('PkWorldProjection179.h','PkWorldClaimProjection180.h'):
  s=read('_PendingPk/World/'+name);assert 'out<<saveWorldId;' in s and 'saveWorld->VecInWorld(projected.GetPos())' in s
 db=read('_PendingPk/Database/PkDropAdmission179.inl')
 assert db.count('ReadPkSaveSnapshotV1(snapshot,projected,')==2
 assert db.count('ReadPkSaveSnapshotV1(replay,*cached,')==2
 assert 'projected.m_dwWorldID=request.worldId;' not in db
 assert 'target.m_dwWorldID=world;' in db
 assert 'if(!savedWorld||!savedWorld->VecInWorld(pUser->GetPos()))' in read('WorldServer/DPDatabaseClient.cpp')
 assert 'NativeRevivalModeV1(point,false)' in read('_Common/WorldMng.cpp')
 assert 'destination&&!destination->VecInWorld(vPos)' in read('_Common/Mover.cpp')
 world=read('_Common/World.cpp')
 assert world.index('if(!pWorld->VecInWorld(vPos)||pWorld->m_cbAddObjs<0')<world.index('pUser->RemoveItFromView( TRUE );',world.index('void CWorld::_replace'))
 assert 'pWorld->m_cbModifyLink>=MAX_MODIFYLINK' in read('_Common/Obj.cpp')
 # Protected native V5 collision sources; update only after explicit approval.
 protected_collision = {'_AIInterface/ActionMoverCollision.cpp': '077c29b108bc94f78501ee0035b3edd99597fed3975da42bdcb04fea3de07f09', '_Common/Object3D.cpp': '119d04bcbbc6827a66c8ff1af2d4b4c6f91d30754b597892146f53ba6a4bf04d', '_Common/WorldIntersect.cpp': '9fb38d633bade506616cc894bda1c4b3de6f474a5807d2760f7b71b7629390d3'}
 for filename,digest in protected_collision.items():
  assert hashlib.sha256((SRC/filename).read_bytes()).hexdigest()==digest, 'Classic collision changed: '+filename
 assert 'ClipAxis(' not in read('_Common/WorldPositionV1.h')
 assert 'pObj->GetWorld()!=GetWorld()' in read('_Common/movermove.cpp')
 assert 'GetWorld()!=pMover->GetWorld()' in read('_Common/Mover.cpp')
 server=read('WorldServer/DPSrvr.cpp')
 assert server.count('WorldPositionV1::Finite(fAngleX,fAccPower,fTurnAngle)')>=4
 client=read('Neuz/DPClient.cpp')
 assert client.count('pMover->GetWorld()->VecInWorld(v)&&WorldPositionV1::Finite')>=6
 assert 'if(ar.IsOverrun()||!descriptor||!descriptor->IsValid()' in client
 assert 'pMover->GetPos()!=vPos' in client and 'pUser->GetPos()!=vPos' in server
 assert 'if(ar.IsOverrun()||!WorldPositionV1::ValidRange(fRange))return;' in client
 assert 'if(!_finite((double)fAngX))return;' in read('_Common/Obj.cpp')
 print('PASS: protected original movement, mesh and world collision sources (3/3 exact hashes)')
 assert read('_Common/Respawn.cpp').count('pWorld->VecInWorld(v)?pWorld->GetHeightAttribute(v.x,v.z):-1')==4

 def run(arch):
  with TemporaryDirectory(prefix='fv5-world-position-') as td:
   w=Path(td);(w/'fixture.cpp').write_text(FIXTURE,encoding='ascii')
   cmd=f'call "{args.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 /I"{SRC/"_Common"}" fixture.cpp /Fe:fixture.exe && fixture.exe'
   (w/'run.cmd').write_text('@echo off\n'+cmd+'\nexit /b %errorlevel%\n',encoding='ascii')
   x=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=w,capture_output=True,text=True,timeout=90)
   print(arch,x.stdout.strip(),x.stderr.strip(),flush=True)
   if x.returncode:raise RuntimeError('Position regression failed')
 with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(run,('x86','x64')))
if __name__=='__main__':main()
