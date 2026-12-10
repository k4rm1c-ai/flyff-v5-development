"""Original Studio shell, sharing ResourceStudio's existing handlers."""
from __future__ import annotations
import base64, io, json, os, re, sys, threading, traceback, subprocess
from functools import lru_cache
from pathlib import Path
from http.server import ThreadingHTTPServer
from urllib.parse import urlsplit,parse_qs
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent))
# Existing backend remains installed and unchanged.
import server as legacy
import workspace as ws
from native_ui import Layout,sha
import promotion,skill_editor,asset_editor,native_world,native_motion_fx,control_center,native_model,native_placement,native_rig_preview,native_attachment,native_world_scene,corejson_candidates,native_gameplay,management_center,release_review,native_localization,asset_library,native_collection,native_event_settings,native_character,native_multitile,coordinated_release,native_ui_preview,studio_actions,qa_runner,ui_edit,ui_usage,native_world_surface,native_scenery_transfer,native_world_minimap,native_world_create,native_model_exchange,native_model_geometry,native_sfx_composition,native_sfx_playback,native_sfx_create,native_model_create,native_model_replace,native_model_registration,runtime_ui_review,runtime_modal_review
from PIL import Image
PORT=int(os.environ.get('FLYFF_ORIGINAL_STUDIO_PORT','8767'))
HOST=f'127.0.0.1:{PORT}'
CATALOG=ws.Catalog()
LOCK=threading.RLock()
LAYOUT=None
def layout():
    global LAYOUT
    raw=(ws.ROOT/'Client/resdata.inc').read_bytes()
    with LOCK:
        if LAYOUT is None or LAYOUT.raw!=raw:LAYOUT=Layout(raw)
        return LAYOUT
@lru_cache(maxsize=512)
def texture(name):
    if not isinstance(name,str) or not re.fullmatch(r'[\w .()-]{1,128}\.(?:tga|dds|bmp|png|jpg)',name,re.I):raise ValueError('Invalid texture name')
    root=ws.ROOT/'Client/Theme/Default';p=(root/name).resolve()
    if not p.is_relative_to(root.resolve()) or not p.is_file() or p.stat().st_size>8_000_000:raise ValueError('Texture unavailable')
    with Image.open(p) as im:
        if im.width*im.height>8_000_000:raise ValueError('Texture too large')
        im=im.convert('RGBA');im.thumbnail((1024,1024));out=io.BytesIO();im.save(out,format='PNG');return out.getvalue()
PAGES={'/legacy':'index.html','/item-properties':'item-property-center.html','/mover-properties':'mover-property-center.html','/original-text':'original-text.html','/server-db':'server-db.html','/database-center':'server-db.html','/server-center':'server-control.html','/source-center':'source-center.html','/client-center':'client-center.html','/program-center':'program-center.html','/grouped-center':'grouped-center.html','/studio':'studio-hub.html'}
class Handler(legacy.Handler):
    def allowed(self):
        return self.headers.get('Host','')==HOST and self.headers.get('Sec-Fetch-Site','')!='cross-site'
    def payload(self,raw,content_type):
        self.send_response(200);self.send_header('Content-Type',content_type);self.send_header('Content-Length',str(len(raw)));self.send_header('Cache-Control','no-store');self.send_header('X-Content-Type-Options','nosniff');self.send_header('Referrer-Policy','no-referrer');self.send_header('X-Frame-Options','SAMEORIGIN');self.end_headers();self.wfile.write(raw)
    def do_GET(self):
        if not self.allowed():return self.respond({'error':'Use the local Original Studio address'},403)
        u=urlsplit(self.path);p=u.path;q={k:v[0] for k,v in parse_qs(u.query).items()}
        try:
            if p in ('/','/app.css','/app.js','/layout.js','/legacy-theme.css','/skills.js','/world.js','/terrain_surface.js','/world_minimap.js','/world_create.js','/motion_fx.js','/sfx_composition.js','/sfx_playback.js','/sfx_create.js','/control.js','/model_viewer.js','/model_create.js','/placement.js','/desktop_shell.js','/world_scene.js','/corejson_center.js','/gameplay_editor.js','/management.js','/release_center.js','/localization.js','/asset_library.js','/collection.js','/event_climate.js','/character_composer.js','/multitile.js','/coordinated_release.js','/studio_actions.js'):
                name='index.html' if p=='/' else p[1:];mime='text/html' if name.endswith('html') else 'text/css' if name.endswith('css') else 'text/javascript'
                return self.payload((HERE/name).read_bytes(),mime+'; charset=utf-8')
            if p in PAGES:
                raw=(HERE.parent/PAGES[p]).read_text(encoding='utf-8-sig')
                # One application theme; only the development pages change.
                raw=raw.replace('</head>','<link rel="stylesheet" href="/legacy-theme.css"></head>',1)
                return self.payload(raw.encode('utf-8'),'text/html; charset=utf-8')
            if p=='/v2/actions/qa-status':return self.respond(qa_runner.status())
            if p=='/v2/actions/tools':return self.respond(studio_actions.tools())
            if p=='/v2/actions/display':return self.respond(studio_actions.display_info())
            if p=='/v2/actions/diagnostics':return self.respond(studio_actions.diagnostics())
            if p=='/v2/actions/db-backups':return self.respond(studio_actions.backup_list())
            if p=='/v2/actions/migration':return self.respond(studio_actions.migration_review(ws.ROOT,q['id']))
            if p=='/v2/collection/catalog':return self.respond(native_collection.catalog())
            if p=='/v2/collection/timing':return self.respond(native_collection.behavior_info())
            if p=='/v2/localization/records':return self.respond(native_localization.listing(q.get('q',''),q.get('page',1)))
            if p=='/v2/localization/record':return self.respond(native_localization.inspect(q['id']))
            if p=='/v2/asset/copies':return self.respond(asset_library.copies(CATALOG,q['id']))
            if p=='/v2/asset/references':return self.respond(asset_library.references(CATALOG,q['id']))
            if p=='/v2/coordinated-release/options':return self.respond(coordinated_release.available())
            if p=='/v2/release':return self.respond(release_review.release_status())
            if p=='/v2/release/backup':return self.respond(release_review.verify_backup(q['name']))
            if p=='/v2/management/source':return self.respond(management_center.source_overview(CATALOG))
            if p=='/v2/management/search':return self.respond(management_center.source_search(CATALOG,q['q'],q.get('mode','symbols'),q.get('owner','')))
            if p=='/v2/management/snippet':return self.respond(management_center.source_snippet(CATALOG,q['id'],q.get('line',1),q.get('sha256','')))
            if p=='/v2/management/qa':return self.respond(management_center.qa_register())
            if p=='/v2/management/build':return self.respond(management_center.build_overview())
            if p=='/v2/management/database':return self.respond(management_center.database_objects(q['database']))
            if p=='/v2/management/db-object':return self.respond(management_center.database_object(q['database'],int(q['id'])))
            if p=='/v2/management/migrations':return self.respond(management_center.migration_inventory())
            if p=='/v2/stats':return self.respond(CATALOG.stats())
            if p=='/v2/files':return self.respond(CATALOG.search(q.get('q',''),q.get('root',''),q.get('kind',''),q.get('page',1),q.get('limit',80)))
            if p=='/v2/file':
                info=CATALOG.inspect(q['id'])
                info['replacement_supported']=not info['protected'] and info['extension'] in asset_editor.SUPPORTED and info['size']<=asset_editor.MAX and info['mode']=='asset'
                return self.respond(info)
            if p=='/v2/audio':
                file,row=CATALOG.resolve(q['id']);ext=file.suffix.lower()
                if row['protected'] or ext not in ('.wav','.mp3','.ogg') or file.stat().st_size>16*1024*1024:raise ValueError('Audio preview unavailable')
                return self.payload(file.read_bytes(),{'.wav':'audio/wav','.mp3':'audio/mpeg','.ogg':'audio/ogg'}[ext])
            if p=='/v2/ui':return self.respond({'sha256':sha(layout().raw),'rows':layout().index(),'controls':sum(len(a['controls']) for a in layout().apps),'runtime_windows':ui_usage.runtime_locations()})
            if p=='/v2/ui/runtime-review':return self.respond(runtime_ui_review.inspect_runtime(ws.ROOT))
            if p=='/v2/ui/runtime-modal':return self.respond(runtime_modal_review.description(ws.ROOT,q['window']))
            if p=='/v2/ui/applet':
                doc=layout();a=doc.bykey.get(q['key'])
                if a is None:raise ValueError('Unknown applet')
                return self.respond({'sha256':sha(doc.raw),'applet':a,'appearance':native_ui_preview.appearance(doc,q['key']),'editor':ui_edit.inspect(doc,q['key'])})
            if p=='/v2/ui/usage':return self.respond(ui_usage.location(layout(),q['key']))
            if p=='/v2/ui/sprite':return self.payload(native_ui_preview.png(native_ui_preview.sprite(ws.ROOT,q['name'],int(q['frames']),int(q['state']))),'image/png')
            if p=='/v2/texture':return self.payload(texture(q['name']),'image/png')
            if p=='/v2/drafts':return self.respond(ws.list_drafts())
            if p=='/v2/promotions':return self.respond(promotion.status())
            if p=='/v2/event-climate':return self.respond(native_event_settings.info())
            if p=='/v2/gameplay/sources':return self.respond(native_gameplay.sources(q['domain']))
            if p=='/v2/gameplay/records':return self.respond(native_gameplay.list_rows(q['domain'],q['name'],q.get('q',''),q.get('page',1)))
            if p=='/v2/gameplay/record':return self.respond(native_gameplay.inspect(q['domain'],q['name'],q['id']))
            if p=='/v2/corejson/records':return self.respond(corejson_candidates.list_rows(q['table'],q.get('q',''),q.get('page',1)))
            if p=='/v2/corejson/record':return self.respond(corejson_candidates.inspect(q['table'],q['id']))
            if p=='/v2/corejson/candidates':return self.respond(corejson_candidates.candidates())
            if p=='/v2/skills':return self.respond(skill_editor.list_rows(q['table'],q.get('q',''),q.get('page',1)))
            if p=='/v2/skill':return self.respond(skill_editor.inspect(q['table'],q['id']))
            if p=='/v2/draft':return self.respond(ws.review_draft(q['id']))
            if p=='/v2/multitile':return self.respond(native_multitile.view(ws.ROOT,q['world'],int(q['x']),int(q['z'])))
            if p=='/v2/world-scene':return self.respond(native_world_scene.scene(CATALOG,q['id']))
            if p=='/v2/scenery-transfer':return self.respond(native_scenery_transfer.inspect(ws.ROOT,q['world'],q['source'],q['destination']))
            if p=='/v2/scenery-catalog':return self.respond(native_world_scene.scenery_catalog())
            if p=='/v2/scenery-asset':return self.respond(native_world_scene.scenery_asset(ws.ROOT,int(q['object_id'])))
            if p=='/v2/world-create/archive':
                raw,_=native_world_create.archive(q['id']);return self.payload(raw,'application/zip')
            if p=='/v2/worlds':return self.respond(native_world.worlds())
            if p=='/v2/world':return self.respond(native_world.world(CATALOG,q['id']))
            if p=='/v2/terrain':return self.respond(native_world.terrain_info(CATALOG,q['id']))
            if p=='/v2/terrain-surface/textures':return self.respond(native_world_surface.texture_catalog())
            if p=='/v2/terrain-surface':return self.respond(native_world_surface.view(CATALOG,q['id']))
            if p=='/v2/model-create/textures':return self.respond(native_model_create.textures())
            if p=='/v2/model-create/archive':
                raw,_=native_model_create.archive(q['id']);return self.payload(raw,'application/zip')
            if p=='/v2/sfx-create/archive':
                raw,_=native_sfx_create.archive(q['id']);return self.payload(raw,'application/zip')
            if p=='/v2/sfx-playback/texture':
                _,raw=native_sfx_playback.texture(ws.ROOT,q['name'],q['sha256']);return self.payload(raw,'image/png')
            if p=='/v2/sfx-composition/catalog':return self.respond(native_sfx_composition.catalog())
            if p=='/v2/sfx-composition/donor':return self.respond(native_sfx_composition.donor(ws.ROOT,q['id']))
            if p=='/v2/motion-fx':return self.respond(native_motion_fx.inspect(CATALOG,q['id']))
            if p=='/v2/motion-fx/key':return self.respond(native_motion_fx.key(CATALOG,q['id'],int(q['bone']),int(q['frame'])))
            if p=='/v2/control':return self.respond(control_center.snapshot())
            if p=='/v2/character/options':return self.respond(native_character.choices(CATALOG,q['sex']))
            if p=='/v2/model':return self.respond(native_model.inspect(CATALOG,q['id'],int(q.get('lod',0))))
            if p=='/v2/attachments':return self.respond(native_attachment.inspect(CATALOG,q['id']))
            if p=='/v2/model/clips':return self.respond(native_rig_preview.list_clips(CATALOG,q['id']))
            if p=='/v2/model/animation':return self.respond(native_rig_preview.bake(CATALOG,q['id'],q['animation'],int(q.get('lod',0))))
            if p=='/v2/placement':return self.respond(native_placement.inspect(CATALOG,q['id']))
            if p=='/v2/model/texture':
                name=q['name']
                if not re.fullmatch(r'[A-Za-z0-9_(). -]{1,59}\.(?:dds|tga|bmp|png|jpg)',name,re.I):raise ValueError('Invalid native texture name')
                root=ws.ROOT/'Client/Model/Texture';file=root/name
                if not file.is_file() or file.is_symlink() or ws.is_reparse(file) or not file.resolve().is_relative_to(root.resolve()) or file.stat().st_size>8_000_000:raise ValueError('Model texture unavailable')
                with Image.open(file) as im:
                    if not 0<im.width*im.height<=8_000_000:raise ValueError('Texture dimensions exceed preview limit')
                    im=im.convert('RGBA');im.thumbnail((1024,1024));b=io.BytesIO();im.save(b,format='PNG');return self.payload(b.getvalue(),'image/png')
            if p=='/v2/records':
                tables={'items':'propItem.txt','monsters':'propMover.txt','skills':'propSkill.txt','skill-levels':'propSkillAdd.csv'}
                table=tables[q['table']];doc=json.loads((ws.ROOT/'Client/CoreJson'/(table+'.runtime.json')).read_text(encoding='utf-8'))
                rows=doc['rows'];needle=q.get('q','').casefold();page=max(1,int(q.get('page',1)))
                if needle:rows=[x for x in rows if needle in (x['symbol']+' '+str(x.get('names',''))+' '+str(x['properties'].get('dwID',''))).casefold()]
                return self.respond({'table':table,'total':len(rows),'page':page,'rows':rows[(page-1)*30:page*30],'read_only':True})
            if p.startswith('/v2/'):return self.respond({'error':'Unknown route'},404)
            return super().do_GET()
        except (ValueError,KeyError,TypeError,OSError,UnicodeError,subprocess.SubprocessError) as e:return self.respond({'error':str(e)[:400]},400)
    def do_POST(self):
        if not self.allowed() or self.headers.get('Origin','')!='http://'+HOST:return self.respond({'error':'Local same-origin request required'},403)
        p=urlsplit(self.path).path
        if not p.startswith('/v2/'):
            # Serialize canonical launch/build actions with all resource
            # transactions. Preserve the existing backend's token/confirmation.
            if p in ('/api/server-control/execute','/api/program-center/execute'):
                try:
                    with promotion.operation():return super().do_POST()
                except (ValueError,OSError,TypeError) as e:return self.respond({'error':str(e)[:400]},400)
            return super().do_POST()
        try:
            n=int(self.headers.get('Content-Length','0'))
            if not 0<n<=6_000_000:raise ValueError('Invalid request size')
            data=json.loads(self.rfile.read(n))
            if p=='/v2/refresh':
                texture.cache_clear();return self.respond(CATALOG.refresh())
            if p=='/v2/ui/runtime-review':return self.respond(runtime_ui_review.preview_runtime(ws.ROOT,data))
            if p=='/v2/ui/runtime-review/archive':return self.payload(runtime_ui_review.archive_runtime(ws.ROOT,data),'application/zip')
            if p=='/v2/ui/runtime-modal':return self.respond(runtime_modal_review.preview(ws.ROOT,data))
            if p=='/v2/ui/runtime-modal/archive':return self.payload(runtime_modal_review.archive(ws.ROOT,data),'application/zip')
            if p=='/v2/ui/preview-skin':return self.respond(native_ui_preview.render_skin(layout(),data))
            if p=='/v2/ui/preview-edit':return self.respond(ui_edit.preview(layout(),data))
            if p=='/v2/ui/validate':
                doc=layout()
                if data.get('sha256')!=sha(doc.raw):raise ValueError('UI source changed; reload')
                _,m=(ui_edit.apply(doc,data['applets']) if 'applets' in data else doc.patch(data.get('patches')));return self.respond(m)
            if p=='/v2/ui/draft':return self.respond(ws.ui_draft(data))
            if p=='/v2/text/draft':return self.respond(ws.text_draft(CATALOG,data))
            if p=='/v2/actions/qa-run':return self.respond(qa_runner.run(data))
            if p=='/v2/actions/open-tool':return self.respond(studio_actions.open_tool(CATALOG,data))
            if p=='/v2/actions/display-apply':return self.respond(studio_actions.display_apply(data))
            if p=='/v2/actions/client-launch':return self.respond(studio_actions.launch_client(data))
            if p=='/v2/actions/db-backup':return self.respond(studio_actions.database_backup(data))
            if p=='/v2/actions/db-verify':return self.respond(studio_actions.backup_verify(data))
            if p=='/v2/actions/program-preview':return self.respond(studio_actions.program_preview(data))
            if p=='/v2/actions/program-execute':return self.respond(studio_actions.program_execute(data))
            if p=='/v2/coordinated-release/plan':return self.respond(coordinated_release.plan(data))
            if p=='/v2/coordinated-release/rehearse':return self.respond(coordinated_release.rehearse(data))
            if p=='/v2/release/preflight':
                if data!={}:raise ValueError('Preflight accepts no command arguments')
                with promotion.operation():return self.respond(release_review.preflight())
            if p=='/v2/release/candidate-review':
                if set(data)!={'id'}:raise ValueError('Invalid candidate review request')
                with promotion.operation():return self.respond(release_review.candidate_replay(data['id']))
            if p=='/v2/release/recovery/preview':return self.respond(release_review.recovery_preview(data))
            if p=='/v2/release/recovery/execute':return self.respond(release_review.recover(data))
            if p=='/v2/management/build-audit':
                if data!={}:raise ValueError('Audit accepts no command arguments')
                with promotion.operation():return self.respond(management_center.build_audit())
            if p=='/v2/event-climate/draft':return self.respond(native_event_settings.draft(data))
            if p=='/v2/gameplay/draft':return self.respond(native_gameplay.draft(data))
            if p=='/v2/corejson/candidate':return self.respond(corejson_candidates.create(data))
            if p=='/v2/skill/draft':return self.respond(skill_editor.draft(data))
            if p=='/v2/collection/timing-draft':return self.respond(native_collection.draft(data))
            if p=='/v2/localization/draft':return self.respond(native_localization.draft(data))
            if p=='/v2/asset/paired-draft':return self.respond(asset_library.draft(CATALOG,data))
            if p=='/v2/asset/draft':return self.respond(asset_editor.draft(CATALOG,data))
            if p=='/v2/world-create/preview':return self.respond(native_world_create.preview(data))
            if p=='/v2/world-create/draft':return self.respond(native_world_create.draft(data))
            if p=='/v2/world-minimap':return self.respond(native_world_minimap.generate(data))
            if p=='/v2/scenery-transfer/preview':return self.respond(native_scenery_transfer.preview(data))
            if p=='/v2/scenery-transfer/draft':return self.respond(native_scenery_transfer.draft(data))
            if p=='/v2/landscape-objects/draft':return self.respond(native_world_scene.draft(CATALOG,data))
            if p=='/v2/world/draft':return self.respond(native_world.world_draft(CATALOG,data))
            if p=='/v2/multitile/draft':return self.respond(native_multitile.draft(data))
            if p=='/v2/terrain/draft':return self.respond(native_world.terrain_draft(CATALOG,data))
            if p=='/v2/terrain-surface/preview':return self.respond(native_world_surface.preview(CATALOG,data))
            if p=='/v2/terrain-surface/draft':return self.respond(native_world_surface.draft(CATALOG,data))
            if p=='/v2/sfx-create/identity':return self.respond(native_sfx_create.inspect(ws.ROOT,data))
            if p=='/v2/sfx-create/preview':return self.respond(native_sfx_create.preview(data))
            if p=='/v2/sfx-create/draft':return self.respond(native_sfx_create.draft(data))
            if p=='/v2/sfx-create/playback':return self.respond(native_sfx_create.prepare(CATALOG,data))
            if p=='/v2/sfx-playback/prepare':return self.respond(native_sfx_playback.prepare(CATALOG,data))
            if p=='/v2/sfx-composition/preview':return self.respond(native_sfx_composition.preview(CATALOG,data))
            if p=='/v2/sfx-composition/draft':return self.respond(native_sfx_composition.draft(CATALOG,data))
            if p=='/v2/motion-fx/preview':return self.respond(native_motion_fx.effect_preview(CATALOG,data))
            if p=='/v2/motion-fx/draft':return self.respond(native_motion_fx.draft(CATALOG,data))
            if p=='/v2/attachments/draft':return self.respond(native_attachment.draft(CATALOG,data))
            if p=='/v2/character/preview':return self.respond(native_character.bake(CATALOG,data))
            if p=='/v2/model/exchange/export':
                raw,_=native_model_exchange.archive(CATALOG,data);return self.payload(raw,'application/zip')
            if p=='/v2/model/exchange/review':return self.respond(native_model_exchange.review_import(CATALOG,data))
            if p=='/v2/model-create/preview':return self.respond(native_model_create.preview(data))
            if p=='/v2/model-create/draft':return self.respond(native_model_create.draft(data))
            if p=='/v2/model-create/registration-review':return self.respond(native_model_registration.preview(data))
            if p=='/v2/model-create/registration-archive':
                raw,_=native_model_registration.archive(data);return self.payload(raw,'application/zip')
            if p=='/v2/model/replace/preview':return self.respond(native_model_replace.preview(CATALOG,data))
            if p=='/v2/model/replace/archive':
                raw,_=native_model_replace.archive(CATALOG,data);return self.payload(raw,'application/zip')
            if p=='/v2/model/geometry/preview':return self.respond(native_model_geometry.preview(CATALOG,data))
            if p=='/v2/model/geometry/import-preview':return self.respond(native_model_geometry.import_preview(CATALOG,data))
            if p=='/v2/model/geometry/draft':return self.respond(native_model_geometry.draft(CATALOG,data))
            if p=='/v2/model/draft':return self.respond(native_model.draft(CATALOG,data))
            if p=='/v2/placement/draft':return self.respond(native_placement.draft(CATALOG,data))
            if p=='/v2/deploy/preview':return self.respond(promotion.preview(data))
            if p=='/v2/deploy/apply':
                result=promotion.apply_transaction(data);texture.cache_clear();return self.respond(result)
            if p=='/v2/deploy/undo':
                result=promotion.undo_transaction(data);texture.cache_clear();return self.respond(result)
            if p=='/v2/ui/apply':return self.respond(promotion.apply(data))
            if p=='/v2/ui/undo':return self.respond(promotion.undo(data))
            return self.respond({'error':'Unknown route'},404)
        except (ValueError,KeyError,TypeError,OSError,UnicodeError) as e:return self.respond({'error':str(e)[:400]},400)
def main():
    legacy.codec.validate_bundle(legacy.DOCS,legacy.codec.numeric_definitions(legacy.SOURCE))
    stats=CATALOG.refresh();doc=layout()
    print(f"Original Studio indexed {stats['count']:,} files; {len(doc.apps)} applet records; {sum(len(a['controls']) for a in doc.apps)} native controls",flush=True)
    with ThreadingHTTPServer(('127.0.0.1',PORT),Handler) as httpd:
        print('READY http://'+HOST+'/',flush=True);httpd.serve_forever()
if __name__=='__main__':main()
