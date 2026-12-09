'''Human-readable field comparison derived from exact validated resource bytes.'''
from __future__ import annotations
import struct
from native_ui import Layout
import native_world as nw,native_motion_fx as mf,native_model as nm,native_placement as np
def summarize(v):
    kind=v['kind'];a,b=v['old'][0],v['new'][0];rows=[]
    def add(record,field,before,after):
        if before!=after:rows.append({'record':record,'field':field,'before':before,'after':after})
    if kind=='Native UI layout':
        x,y=Layout(a),Layout(b)
        intent=v['validation'].get('ui_edit_v2')
        if intent:
            import ui_edit
            for spec in intent['applets']:
                key=spec['key'];old=x.bykey[key];new=y.bykey[key]
                am,cm,_,_=ui_edit.field_meta(x,key);an,cn,_,_=ui_edit.field_meta(y,key)
                for k in spec['fields']:add(key,k,am['values'][k],an['values'][k])
                removed={e['key'] for e in spec['controls'] if e.get('delete') is True}
                order=[c['key'] for c in old['controls'] if c['key'] not in removed]+[e['key'] for e in spec['controls'] if 'add' in e]
                desired_order=spec.get('order',order)
                if desired_order!=order:add(key,'Control stacking order',order,desired_order)
                mapped=dict(zip(desired_order,(c['values'] for c in cn.values())))
                for e in spec['controls']:
                    k=e['key']
                    if e.get('delete') is True:add(k,'Control removed',cm[k]['values'],None)
                    elif 'add' in e:add(k,'Control added',None,mapped[k])
                    else:
                        for f in e['fields']:add(k,f,cm[k]['values'][f],mapped[k][f])
        else:
            for old,new in zip(x.apps,y.apps):
                for k in ('title','width','height'):add(old['key'],k,old[k],new[k])
                for c,d in zip(old['controls'],new['controls']):
                    for k in ('rect','title'):add(c['key'],k,c[k],d[k])
    else:
        intent=v['validation']['replay_v1'];edits=intent['changes'];rel=intent['id']
        if kind=='Native world spawn draft':
            x={r['id']:r for r in nw.Regions(a).rows};y={r['id']:r for r in nw.Regions(b).rows}
            for e in edits:
                c,d=x[e['id']],y[e['id']];label='Spawn '+c['id']+' / object '+str(c['object_id'])+' / line '+str(c['line'])
                for k in e['fields']:add(label,k,c[k],d[k])
        elif kind=='Native terrain height draft':
            for e in edits:
                x,z=e['x'],e['z'];at=12+(z*129+x)*4
                old,flag=nw.split_height(struct.unpack_from('<f',a,at)[0]);new,flag2=nw.split_height(struct.unpack_from('<f',b,at)[0])
                assert flag==flag2
                add('Vertex '+str(x)+', '+str(z),'Height (collision class '+str(flag)+')',round(old,6),round(new,6))
        elif kind=='Native terrain surface draft':
            import native_world_surface as surface
            rows.extend(surface.compare(a,b))
        elif kind=='Native landscape object draft':
            import native_world_scene as ns
            structural=[e for e in edits if 'operation' in e];fields=[e for e in edits if 'operation' not in e]
            _,x,_=ns.parse(a)
            _,y,_=ns.parse(ns.transform_patch(a,fields)[0] if structural and fields else (a if structural else b))
            for e in fields:
                c,d=x[e['id']],y[e['id']];label='Landscape object '+str(c['object_id'])+' / record '+str(c['id'])
                for k in e['fields']:add(label,k,c[k],d[k])
            for e in structural:
                if e['operation']=='place':
                    add('Landscape object '+str(e['object_id']),'New static placement',None,e['fields']);continue
                c=y[e['id']];label='Landscape object '+str(c['object_id'])+' / record '+str(c['id'])
                if e['operation']=='delete':add(label,'Placement removed',{k:c[k] for k in ('x','y','z','angle','scale')},None)
                else:add(label,'Placement duplicated',None,{**{k:c[k] for k in ('x','y','z','angle','scale')},**e['fields']})
        elif kind=='Native world placement draft':
            x,y=np.parse(a),np.parse(b)
            for e in edits:
                c,d=x[e['id']],y[e['id']];label=c['name']+' / record '+str(c['id'])
                for k in e['fields']:add(label,k,c[k],d[k])
        elif kind=='Native animation draft':
            x,y=mf.motion(a),mf.motion(b)
            if 'speed' in edits:add(rel.rsplit('/',1)[-1],'Native frame advance',x['speed'],y['speed'])
            for e in edits.get('keys',[]):
                i,j=e['bone'],e['frame'];at=x['bones'][i]['offset']+j*28+16;at2=y['bones'][i]['offset']+j*28+16
                label=x['bones'][i]['name']+' / frame '+str(j)
                if 'translation' in e:add(label,'Translation',list(struct.unpack_from('<3f',a,at)),list(struct.unpack_from('<3f',b,at2)))
                if 'quaternion' in e:add(label,'Rotation quaternion',list(struct.unpack_from('<4f',a,at-16)),list(struct.unpack_from('<4f',b,at2-16)))
        elif kind=='Native effect composition draft':
            rows.extend(v['validation']['composition_changes'])
        elif kind=='Native effect draft':
            structural=[e for e in edits if 'operation' in e]
            fields=[e for e in edits if 'operation' not in e]
            x=mf.sfx(a);y=mf.sfx(mf.sfx_field_patch(a,fields)[0] if structural and fields else (a if structural else b))
            for e in structural:
                c=x['parts'][e['part']];label='Part '+str(c['index'])+' / '+c['name']
                op=e['operation']
                if op=='delete_part':add(label,'Part removed',c['kind'],None)
                elif op=='duplicate_part':add(label,'Part duplicated',None,c['kind'])
                elif op=='create_part':add(label,'New part created',None,{'kind':c['kind'],'texture':c['texture'],'duration':e['duration']})
                elif op=='delete_key':add(label,'Keyframe removed',c['keys'][e['key']]['frame'],None)
                elif op=='duplicate_key':add(label,'Keyframe duplicated',c['keys'][e['key']]['frame'],e['frame'])
            for e in fields:
                c,d=x['parts'][e['part']],y['parts'][e['part']];label='Part '+str(c['index'])+' / '+c['name']
                if 'particle' in e:
                    for k in e['particle']:add(label,k,c['particle'][k],d['particle'][k])
                elif 'properties' in e:
                    for k in e['properties']:add(label,k,c['properties'][k],d['properties'][k])
                else:
                    old,new=c['keys'][e['key']],d['keys'][e['key']]
                    for k in e['fields']:add(label+' / frame '+str(old['frame']),k,old[k],new[k])
        elif kind=='Native skeleton attachment draft':
            import native_attachment as na
            old={x['name']:x for x in na.records(a)};new={x['name']:x for x in na.records(b)}
            for e in edits:
                x=old[e['name']];y=new[e['name']]
                add(x['name']+' / '+x['bone'],'Local translation',x['translation'],y['translation'])
        elif kind=='Native static geometry draft':
            for row in v['validation']['geometry_changes']:
                add(row['record'],'Static geometry transform',row['before'],row['after'])
        elif kind=='Native model material draft':
            name=rel.rsplit('/',1)[-1];x,y=nm.parse(a,name),nm.parse(b,name)
            if 'scroll' in edits:add(name,'Texture scroll U/V',x['scroll'],y['scroll'])
            for e in edits.get('materials',[]):
                c=x['objects'][e['object']];d=y['objects'][e['object']];old=c['materials'][e['material']];new=d['materials'][e['material']]
                label='LOD '+str(c['group'])+' / object '+str(c['id'])+' / material '+str(old['index'])
                for k in e['fields']:add(label,k,old[k],new[k])
    if not rows:raise ValueError('No changed supported fields found in replay')
    return {'change_count':len(rows),'changes':rows[:150],'changes_truncated':len(rows)>150}
