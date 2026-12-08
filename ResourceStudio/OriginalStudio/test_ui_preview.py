"""Read-only native layout renderer checks; no changes to canonical files."""
from pathlib import Path
import base64,io,unittest,copy
from PIL import Image
import numpy as np
import native_ui as ui,native_ui_preview as p,workspace as ws

ROOT=ws.ROOT
DOC=ui.from_file(ROOT)
HASH=ui.sha(DOC.raw)
def req(key,**kwargs):
    a=DOC.bykey[key]
    return {'key':key,'sha256':HASH,'width':a['width'],'height':a['height'],'rects':{},**kwargs}
def image(d):return Image.open(io.BytesIO(base64.b64decode(d['image'].split(',',1)[1]))).convert('RGBA')
class NativePreviewTests(unittest.TestCase):
    def test_styles_and_client_origin(self):
        p.verify_styles(ROOT)
        self.assertEqual(p.insets(0x2410000),[4,22,8,10])
        self.assertEqual(p.insets(0x410000),[4,4,8,10])
        self.assertEqual(p.insets(0x220000),[0,0,0,0])
    def test_frame_tiles(self):
        a=DOC.bykey['APP_STATE_CONFIRM:0'];d=p.render_skin(DOC,req(a['key']))
        self.assertEqual((d['width'],d['height']),(304,128))
        self.assertEqual(d['warnings'],[])
        # Check the independent base frame, then the unaffected caption row
        # of the final composite. The child panel overlaps two pixels of row 1.
        actual=Image.new('RGBA',(304,128))
        p.paint_tiles(actual,p.tile_family(ROOT,'WndTile08.tga','window',26),'window',0,0,304,128)
        self.assertEqual(image(d).crop((0,0,304,16)).tobytes(),actual.crop((0,0,304,16)).tobytes())
        for x,y,i in [(0,0,0),(16,0,1),(288,0,2),(0,16,3),(16,16,4),(288,16,5),(0,96,6),(288,96,8),(288,112,11)]:
            tile=p.pixels(ROOT,'WndTile%02d.tga'%i,26)
            expected=np.array(tile);observed=np.array(actual.crop((x,y,x+16,y+16)))
            mask=expected[:,:,3]!=0
            self.assertTrue(np.array_equal(observed[mask],expected[mask]),(x,y,i))
    def test_panel_coordinates_and_rebuild(self):
        a=DOC.apps[0];c=a['controls'][0]
        d=p.render_skin(DOC,req(a['key']))
        baseline=image(d)
        # Edit field is baked at local (8,8) + native client origin (4,22).
        # Its first panel cell overwrites each nontransparent source pixel.
        tile=np.array(p.pixels(ROOT,'WndEditTile00.tga',26))
        seen=np.array(baseline.crop((12,30,20,38)))
        mask=tile[:8,:,3]!=0
        self.assertTrue(np.array_equal(seen[mask],tile[:8][mask]))
        shifted=[24,8,286,60]
        after=image(p.render_skin(DOC,req(a['key'],rects={c['key']:shifted})))
        self.assertFalse(np.array_equal(np.array(after),np.array(baseline)))
        self.assertEqual(DOC.apps[0]['controls'][0]['rect'],[8,8,286,60])
    def test_native_button_frames(self):
        a=p.appearance(DOC,'APP_STATE_CONFIRM:0');s=a['controls'][1]['sprite']
        self.assertEqual((s['frame_width'],s['height'],s['frames'],s['idle']),(72,20,4,1))
        self.assertEqual(a['controls'][1]['label'],'none')
        im=p.pixels(ROOT,'ButtYes.tga')
        for i in range(4):
            self.assertEqual(p.sprite(ROOT,'ButtYes.tga',4,i).tobytes(),im.crop((i*72,0,(i+1)*72,20)).tobytes())
        self.assertNotEqual(p.sprite(ROOT,'ButtYes.tga',4,0).tobytes(),p.sprite(ROOT,'ButtYes.tga',4,1).tobytes())
    def test_choice_sprite(self):
        a=p.appearance(DOC,'APP_VOICE_CHAT:204')
        s=a['controls'][0]
        self.assertEqual(s['label'],'choice')
        self.assertEqual(s['sprite']['frames'],6)
        self.assertEqual(p.sprite(ROOT,s['sprite']['name'],6,1).size,(14,14))
    def test_fixed_artwork(self):
        key='APP_INVENTORY:114'
        d=p.render_skin(DOC,req(key))
        self.assertEqual(image(d).size,(208,464))
        im=p.pixels(ROOT,'WndExInventory.tga')
        out=np.array(image(d));raw=np.array(im);mask=raw[:,:,3]!=0
        self.assertTrue(np.array_equal(out[mask],raw[mask]))
    def test_captionless_and_duplicates(self):
        a=p.appearance(DOC,'APP_INVENTORY:113');b=p.appearance(DOC,'APP_INVENTORY:114')
        self.assertEqual(a['effective_record'],b['effective_record'])
        self.assertEqual(a['effective_record'],'APP_INVENTORY:114')
        self.assertEqual(a['duplicate_records'],['APP_INVENTORY:113','APP_INVENTORY:114'])
        no=next(x for x in DOC.apps if not int(x['style'],0)&p.STYLE['WBS_CAPTION'])
        self.assertFalse(p.appearance(DOC,no['key'])['caption'])
    def test_tile_rounding(self):
        d=p.render_skin(DOC,req('APP_VOICE_CHAT:204'))
        self.assertEqual((d['width'],d['height']),(320,352))
        self.assertEqual(DOC.bykey['APP_VOICE_CHAT:204']['width'],316)
        d=p.render_skin(DOC,req('APP_MONSTER_COLLECTION:205'))
        self.assertEqual((d['width'],d['height']),(608,320))
    def test_formats_and_alpha(self):
        im=Image.new('RGBA',(2,2),(15,31,47,0))
        dst=Image.new('RGBA',(2,2),(1,2,3,255))
        im.putpixel((0,0),(17,34,51,85))
        p.overwrite(dst,im,(0,0))
        self.assertEqual(dst.getpixel((0,0)),(17,34,51,85))
        self.assertEqual(dst.getpixel((1,0)),(1,2,3,255))
        data=np.asarray(p.pixels(ROOT,'WndTile00.tga',26))
        self.assertTrue(np.all(data%17==0))
    def test_preview_guards(self):
        base=req('APP_STATE_CONFIRM:0')
        for q in ({**base,'sha256':'0'*64},{**base,'key':'../bad'},{**base,'width':True},{**base,'width':4096,'height':4096},{**base,'rects':{'invented':[0,0,1,1]}},{**base,'rects':{DOC.apps[0]['controls'][0]['key']:[0,0,0,1]}}):
            with self.subTest(q=q):
                with self.assertRaises(ValueError):p.render_skin(DOC,q)
        for name,frames,state in [('../x.tga',4,1),('ButtYes.tga',0,0),('ButtYes.tga',4,4)]:
            with self.assertRaises(ValueError):p.sprite(ROOT,name,frames,state)
    def test_uncommented_native_language_blocks(self):
        a=DOC.bykey['APP_VOICE_CHAT:204'];c=a['controls'][0]
        self.assertEqual(a['title'],'Voice Chat')
        self.assertEqual(c['title'],'On')
        self.assertEqual(DOC.bykey['APP_MONSTER_COLLECTION:205']['controls'][0]['title'],'Previous')
        out,report=DOC.patch([{'key':a['key'],'title':'Voice Preview Fixture'},{'key':c['key'],'title':'Enabled Fixture'}])
        after=ui.Layout(out)
        self.assertEqual(after.bykey[a['key']]['title'],'Voice Preview Fixture')
        self.assertEqual(after.bykey[a['key']]['controls'][0]['title'],'Enabled Fixture')
        self.assertEqual(after.bykey[a['key']]['controls'][1:],a['controls'][1:])
        text=out[len(DOC.bom):].decode(DOC.enc)
        expected=DOC.text
        spans=[(DOC.spans[a['key']]['title'],'Voice Preview Fixture'),(DOC.spans[c['key']]['title'],'Enabled Fixture')]
        for (start,end),value in sorted(spans,reverse=True):expected=expected[:start]+value+expected[end:]
        self.assertEqual(text,expected)
        self.assertEqual(report['changed_fields'],2)
    def test_native_resource_unchanged(self):
        self.assertEqual((ROOT/'Client/resdata.inc').read_bytes(),DOC.raw)
        self.assertEqual((ROOT/'Source/resource/resdata.inc').read_bytes(),DOC.raw)
if __name__=='__main__':unittest.main(verbosity=2)
