"""Deterministic, conservative endpoint-collapse LODs for static OBJ geometry.

No dependencies beyond numpy. Preserve original split attributes, boundary
and crease vertices, indexed edge incidence, and local manifold links.
This is not a general-purpose QEM or global intersection/visual-error proof.
"""
from __future__ import annotations
from collections import Counter,defaultdict
import heapq,math,threading
import numpy as np

VERSION='protected-endpoint-collapse-v1'
MAX_ATTEMPTS=120000
LOCK=threading.Lock()

def need(ok,msg):
    if not ok:raise ValueError(msg)

def options(q):
    need(isinstance(q,dict) and set(q)=={'medium_percent','low_percent','max_error_percent'},'Invalid automatic LOD settings')
    m,l,e=q['medium_percent'],q['low_percent'],q['max_error_percent']
    need(type(m) is int and type(l) is int and 5<=l<m<=95,'Choose low 5% to medium-1%, medium at most 95%')
    need(type(e) in (int,float) and math.isfinite(e) and .5<=e<=25,'Vertex displacement limit must be 0.5-25% of model diagonal')
    return m,l,float(e)

def edges(faces):
    out=defaultdict(list)
    for i,f in enumerate(faces):
        if f is None:continue
        a,b,c=f
        for x,y in ((a,b),(b,c),(c,a)):
            edge=(min(x,y),max(x,y));out[edge].append((i,1 if x<y else -1))
    return out

def abnormalities(edge_map):
    return ({e for e,v in edge_map.items() if len(v)==1},
            {e for e,v in edge_map.items() if len(v)>2 or len(v)==2 and v[0][1]==v[1][1]})

def cross(a,b,c):
    x,y,z=(b[i]-a[i] for i in range(3));X,Y,Z=(c[i]-a[i] for i in range(3))
    return (y*Z-z*Y,z*X-x*Z,x*Y-y*X)

def dot(a,b):return sum(x*y for x,y in zip(a,b))
def length(a):return math.sqrt(dot(a,a))

class Simplifier:
    def __init__(self,g,error):
        self.g=g;self.v=g['indexed'].astype(np.float64).tolist()
        self.xyz=[tuple(v[:3]) for v in self.v];self.uv=[tuple(v[6:]) for v in self.v]
        self.faces=[tuple(map(int,f)) for f in g['indices'].reshape(-1,3)]
        self.total=self.remaining=len(self.faces)
        need(self.total>=4,'Automatic LOD needs at least four input triangles')
        self.inc=[set() for _ in self.v];self.lookup={}
        self.norm=[];self.areas=[];self.uv_areas=[]
        for i,f in enumerate(self.faces):
            key=tuple(sorted(f));need(key not in self.lookup,'Duplicate input triangles: repair the OBJ before automatic LOD')
            self.lookup[key]=i
            for k in f:self.inc[k].add(i)
            n=cross(*(self.xyz[k] for k in f));a=length(n)
            need(a>1e-9 and math.isfinite(a),'Invalid input triangle for automatic LOD')
            self.norm.append(tuple(x/a for x in n));self.areas.append(a);self.uv_areas.append(self.uv_area(f))
        edge_map=edges(self.faces);self.boundary,self.bad=abnormalities(edge_map)
        boundary={k for e in self.boundary for k in e}
        bad={k for e in self.bad for k in e}
        counts=Counter(map(int,g['mapping']));split={i for i,k in enumerate(g['mapping']) if counts[int(k)]>1}
        crease=set()
        for e,inc in edge_map.items():
            if len(inc)==2 and dot(self.norm[inc[0][0]],self.norm[inc[1][0]])<.7071067811865476:
                crease.update(e)
        self.locked=boundary|bad|split|crease
        # A vertex with disconnected incident fans is not manifold even
        # if all its edges have at most two incident triangles.
        for i in range(len(self.v)):
            if i not in self.locked and not self.manifold_link(i):bad.add(i)
        high_valence={i for i,inc in enumerate(self.inc) if len(inc)>128}
        self.locked|=bad|high_valence
        self.protection={'boundary_vertices':len(boundary),'split_uv_or_normal_vertices':len(split),
                         'crease_vertices':len(crease),'nonmanifold_vertices':len(bad),'high_valence_vertices':len(high_valence),'total_protected_vertices':len(self.locked)}
        self.radius=[0.]*len(self.v);self.limit=length(tuple(float(x) for x in g['bounds'][3:]-g['bounds'][:3]))*error/100
        need(self.limit>0 and math.isfinite(self.limit),'Invalid model diagonal')
        self.heap=[];self.queued=set();self.attempts=0;self.collapses=0
        for a,b in sorted(edge_map):self.enqueue(a,b)
    def uv_area(self,f):
        a,b,c=(self.uv[k] for k in f)
        return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])
    def manifold_link(self,i):
        adj=defaultdict(set)
        for fi in self.inc[i]:
            x,y=[k for k in self.faces[fi] if k!=i]
            adj[x].add(y);adj[y].add(x)
        if not adj or any(len(s)!=2 for s in adj.values()):return False
        reached=set();todo=[next(iter(adj))]
        while todo:
            x=todo.pop()
            if x in reached:continue
            reached.add(x);todo.extend(adj[x]-reached)
        return len(reached)==len(adj)
    def enqueue(self,a,b):
        if a==b or a in self.locked or b in self.locked:return
        e=(min(a,b),max(a,b))
        if e in self.queued or not self.inc[a] or not self.inc[b]:return
        d=math.dist(self.xyz[a],self.xyz[b])
        if d>self.limit or dot(self.v[a][3:6],self.v[b][3:6])<.7:return
        self.queued.add(e);heapq.heappush(self.heap,(d,*e))
    def neighbors(self,i):
        return {k for f in self.inc[i] for k in self.faces[f] if k!=i}
    def candidate(self,keep,drop,common,affected):
        replacement={};seen=set()
        for fi in sorted(affected-common):
            old=self.faces[fi];new=tuple(keep if k==drop else k for k in old)
            if len(set(new))!=3:return None
            key=tuple(sorted(new))
            if key in seen or key in self.lookup and self.lookup[key] not in affected:return None
            seen.add(key)
            if old!=new:
                n=cross(*(self.xyz[k] for k in new));area=length(n)
                # Compare with the original face rather than accumulating
                # a series of individually small but ultimately flipped faces.
                if area<=max(1e-9,self.areas[fi]*1e-5) or dot(n,self.norm[fi])<.5*area:return None
                uv0=self.uv_areas[fi];uv1=self.uv_area(new)
                if abs(uv0)>1e-10 and (uv0*uv1<=0 or abs(uv1)<abs(uv0)*1e-5):return None
            replacement[fi]=new
        # A contraction must not silently delete any other source vertex.
        involved={k for fi in affected for k in self.faces[fi]}
        survivors={k for f in replacement.values() for k in f}
        if any(k!=drop and k not in survivors and not (self.inc[k]-affected) for k in involved):return None
        return replacement,involved
    def collapse(self,a,b,d):
        common=self.inc[a]&self.inc[b]
        if len(common)!=2 or not self.manifold_link(a) or not self.manifold_link(b):return False
        opp={k for i in common for k in self.faces[i] if k not in (a,b)}
        if len(opp)!=2 or self.neighbors(a)&self.neighbors(b)!=opp:return False
        affected=self.inc[a]|self.inc[b]
        if len(affected)>130:return False
        choices=sorted((max(self.radius[k],self.radius[v]+d),k,v) for k,v in ((a,b),(b,a)))
        for radius,keep,drop in choices:
            if radius>self.limit:continue
            c=self.candidate(keep,drop,common,affected)
            if c is None:continue
            replacement,involved=c
            for fi in sorted(affected):
                f=self.faces[fi];del self.lookup[tuple(sorted(f))]
                for k in f:self.inc[k].remove(fi)
                self.faces[fi]=None
            for fi,f in replacement.items():
                self.faces[fi]=f;self.lookup[tuple(sorted(f))]=fi
                for k in f:self.inc[k].add(fi)
            self.remaining-=2;self.collapses+=1;self.radius[keep]=radius
            # A rejected edge may become eligible after adjacent topology
            # changes. Requeue only the affected neighborhood.
            for k in sorted(involved):
                if k not in self.locked and self.inc[k]:
                    for j in sorted(self.neighbors(k)):self.enqueue(k,j)
            return True
        return False
    def advance(self,target):
        while self.remaining>target and self.remaining>2 and self.heap and self.attempts<MAX_ATTEMPTS:
            d,a,b=heapq.heappop(self.heap);self.queued.discard((a,b));self.attempts+=1
            if self.inc[a] and self.inc[b]:self.collapse(a,b,d)
        return ('target reached' if self.remaining<=target else 'attempt budget reached' if self.attempts>=MAX_ATTEMPTS else 'protected geometry or displacement limit')
    def snapshot(self,target,reason):
        # Validate boundary and abnormal-edge signatures in source vertex
        # indices before compacting. Protected attributes must still exist.
        fs=[f for f in self.faces if f is not None]
        need(len(fs)==self.remaining and fs,'Invalid generated LOD face count')
        e=edges(fs);boundary,bad=abnormalities(e)
        need(boundary==self.boundary and bad==self.bad,'Simplification changed protected edge topology')
        used=sorted({k for f in fs for k in f});need(self.locked.issubset(used),'Simplification removed a protected vertex')
        old_to_new={k:i for i,k in enumerate(used)}
        original_ids=sorted({int(self.g['mapping'][k]) for k in used})
        om={k:i for i,k in enumerate(original_ids)}
        original=self.g['original'][original_ids].copy();indexed=self.g['indexed'][used].copy()
        mapping=np.asarray([om[int(self.g['mapping'][k])] for k in used],dtype='<u2')
        indices=np.asarray([old_to_new[k] for f in fs for k in f],dtype='<u2')
        need(np.array_equal(original[mapping],indexed[:,:3]),'Generated original/indexed mapping mismatch')
        bounds=np.concatenate((original.min(axis=0),original.max(axis=0))).astype('<f4')
        radius=max(self.radius[k] for k in used)
        need(radius<=self.limit,'Displacement bound exceeded')
        g={'original':original,'indexed':indexed,'mapping':mapping,'indices':indices,'bounds':bounds,
           'triangles':len(fs),'input_sha256':self.g['input_sha256']}
        if 'face_materials' in self.g:
            g['face_materials']=self.g['face_materials'][[i for i,f in enumerate(self.faces) if f is not None]].copy()
            need(set(map(int,g['face_materials']))==set(map(int,self.g['face_materials'])),'Automatic LOD eliminated an entire material')
        return g,{'target_triangles':target,'actual_triangles':len(fs),'target_met':len(fs)<=target,
                  'retained_percent':round(100*len(fs)/self.total,3),'max_vertex_displacement_bound':radius,
                  'stop_reason':reason,'cumulative_collapses':self.collapses,'attempts':self.attempts}

def generate(g,settings):
    m,l,e=options(settings)
    need(LOCK.acquire(blocking=False),'Another automatic LOD generation is running')
    try:
        s=Simplifier(g,e);medium=max(1,math.ceil(s.total*m/100));low=max(1,math.ceil(s.total*l/100))
        mg,mm=s.snapshot(medium,s.advance(medium));lg,lm=s.snapshot(low,s.advance(low))
        need(lg['triangles']<g['triangles'],'No eligible simplification: protected seams/boundaries, local topology or displacement limit. Supply artist-authored LODs or adjust the limit.')
        return [mg,lg],{'algorithm':VERSION,'source_triangles':s.total,'settings':settings,'protection':s.protection,
                         'vertex_displacement_limit':s.limit,'levels':[{'lod':1,**mm},{'lod':2,**lm}],
                         'local_topology_and_uv_orientation_checked':True,'global_intersection_or_surface_error_verified':False}
    finally:LOCK.release()
