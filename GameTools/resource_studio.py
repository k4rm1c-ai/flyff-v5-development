
"""FlyFF Resource Studio: isolated legacy-compatible resource drafts."""
from pathlib import Path
import argparse,copy,datetime,json,sys,tempfile
import tkinter as tk
from tkinter import ttk,filedialog,messagebox
import legacy_resources as codec
import resource_cli as cli
import resource_import_catalog as imports
WORK=Path(__file__).resolve().parents[1]
BASELINE=WORK.parent/'StabilizationRuntime025/Server/Resource'
class ResourceSession:
 def __init__(self,source=BASELINE,json_dir=WORK/'Resources'):
  self.base,self.docs,self.defs,self.stats=cli.checked_bundle(source,json_dir)
  self.source=Path(source)
  self.records={n:{r['id']:r for r in d['rows'] if r['kind']=='record'} for n,d in self.docs.items()}
  self.base_records={n:{r['id']:r for r in d['rows'] if r['kind']=='record'} for n,d in self.base.items()}
 def label(self,table,row):
  if table=='propSkillAdd.csv':return row['values']['dwName']['value']+' / Lv '+str(row['values']['dwSkillLvl']['value'])
  return row['cells'][2].strip().strip('"')
 def search(self,table,query=''):
  q=query.casefold().strip()
  return [r for r in self.records[table].values() if not q or q in (r['id']+' '+self.label(table,r)).casefold()]
 def editable(self,table,row):
  return [f for f in sorted(codec.EDITABLE[table]) if row['values'][f]['kind']=='integer']
 def edit(self,table,id,field,value):
  codec.staged_edit(self.docs[table],id,field,value)
 def revert(self,table,id):
  row=self.records[table][id];row.clear();row.update(copy.deepcopy(self.base_records[table][id]))
 def changes(self):
  out=[]
  for table,records in self.records.items():
   for id,row in records.items():
    old=self.base_records[table][id]
    for field in self.editable(table,row):
     if row['values'][field]!=old['values'][field]:
      out.append((table,id,field,old['values'][field]['value'],row['values'][field]['value']))
  return out
 def verify(self):
  for n in codec.TABLES:codec.require_baseline_compatible(self.base[n],self.docs[n])
  return codec.validate_bundle(self.docs,self.defs)
 def save(self,dest,legacy=False):
  self.verify()
  data={n:codec.export(d) for n,d in self.docs.items()} if legacy else {n+'.json':(json.dumps(d,ensure_ascii=True,separators=(',',':'))+'\n').encode('utf8') for n,d in self.docs.items()}
  cli.write_new_directory(dest,data)
class Studio:
 def __init__(self,root,session):
  self.root=root;self.session=session;self.table=tk.StringVar(value='propItem.txt');self.query=tk.StringVar();self.field=tk.StringVar();self.value=tk.StringVar();self.status=tk.StringVar()
  root.title('FlyFF Resource Studio | Batch 041')
  root.geometry('1200x760');root.minsize(900,600)
  main=ttk.Frame(root,padding=12);main.pack(fill='both',expand=True)
  ttk.Label(main,text='FlyFF Resource Studio',font=('Segoe UI',18,'bold')).pack(anchor='w')
  ttk.Label(main,text='Isolated drafts only. Live game resources are read-only.').pack(anchor='w',pady=(0,8))
  controls=ttk.Frame(main);controls.pack(fill='x',pady=(0,8))
  ttk.Label(controls,text='Table').pack(side='left')
  cb=ttk.Combobox(controls,textvariable=self.table,values=list(codec.TABLES),state='readonly',width=22);cb.pack(side='left',padx=8);cb.bind('<<ComboboxSelected>>',lambda e:self.refresh())
  ttk.Label(controls,text='Search ID or name').pack(side='left')
  search=ttk.Entry(controls,textvariable=self.query,width=35);search.pack(side='left',padx=8);self.query.trace_add('write',lambda *a:self.refresh())
  panes=ttk.Panedwindow(main,orient='horizontal');panes.pack(fill='both',expand=True)
  left=ttk.Frame(panes);right=ttk.Frame(panes);panes.add(left,weight=2);panes.add(right,weight=3)
  self.records=ttk.Treeview(left,columns=('name','numeric'),show='tree headings',selectmode='browse')
  self.records.heading('#0',text='Symbol');self.records.heading('name',text='Name');self.records.heading('numeric',text='ID')
  self.records.column('#0',width=195);self.records.column('name',width=160);self.records.column('numeric',width=65,anchor='e')
  self.tree_scroll(left,self.records);self.records.bind('<<TreeviewSelect>>',lambda e:self.details())
  self.selected=ttk.Label(right,text='Select a record',font=('Segoe UI',11,'bold'));self.selected.pack(anchor='w',pady=(0,6))
  details=ttk.Frame(right);details.pack(fill='both',expand=True)
  self.fields=ttk.Treeview(details,columns=('field','raw','kind'),show='headings',selectmode='browse')
  for name,width in [('field',190),('raw',260),('kind',95)]:self.fields.heading(name,text=name.title());self.fields.column(name,width=width)
  self.tree_scroll(details,self.fields)
  edit=ttk.Frame(right);edit.pack(fill='x',pady=8)
  ttk.Label(edit,text='Draft field').grid(row=0,column=0,sticky='w')
  self.edit_combo=ttk.Combobox(edit,textvariable=self.field,state='readonly',width=22);self.edit_combo.grid(row=0,column=1,padx=5);self.edit_combo.bind('<<ComboboxSelected>>',lambda e:self.load_value())
  ttk.Entry(edit,textvariable=self.value,width=12).grid(row=0,column=2,padx=5)
  self.apply_button=ttk.Button(edit,text='Apply draft',command=self.apply);self.apply_button.grid(row=0,column=3,padx=5)
  ttk.Button(edit,text='Revert record',command=self.revert).grid(row=1,column=1,pady=5,sticky='w')
  ttk.Label(edit,text='Only validated numeric fields are editable in this version.').grid(row=2,column=0,columnspan=4,sticky='w')
  footer=ttk.Frame(main);footer.pack(fill='x',pady=(8,0))
  ttk.Label(footer,textvariable=self.status).pack(side='left')
  ttk.Button(footer,text='Import catalog',command=self.import_catalog).pack(side='right',padx=4)
  ttk.Button(footer,text='Review changes',command=self.review).pack(side='right',padx=4)
  ttk.Button(footer,text='Export legacy draft',command=lambda:self.save(True)).pack(side='right',padx=4)
  ttk.Button(footer,text='Save JSON draft',command=lambda:self.save(False)).pack(side='right',padx=4)
  self.refresh()
 @staticmethod
 def tree_scroll(parent,tree):
  sy=ttk.Scrollbar(parent,orient='vertical',command=tree.yview);sx=ttk.Scrollbar(parent,orient='horizontal',command=tree.xview)
  tree.configure(yscrollcommand=sy.set,xscrollcommand=sx.set);parent.rowconfigure(0,weight=1);parent.columnconfigure(0,weight=1)
  tree.grid(row=0,column=0,sticky='nsew');sy.grid(row=0,column=1,sticky='ns');sx.grid(row=1,column=0,sticky='ew')
 def selected_id(self):
  sel=self.records.selection();return sel[0] if sel else None
 def refresh(self):
  table=self.table.get();rows=self.session.search(table,self.query.get())
  self.records.delete(*self.records.get_children())
  for row in rows:
   self.records.insert('','end',iid=row['id'],text=row['id'],values=(self.session.label(table,row),next(iter(self.session.defs[row['id']]))))
  self.details()
 def details(self):
  table=self.table.get();id=self.selected_id();self.fields.delete(*self.fields.get_children());self.field.set('');self.value.set('')
  row=self.session.records[table].get(id)
  if row:
   self.selected.configure(text=id+' | '+self.session.label(table,row));d=self.session.docs[table];indices=codec.field_indices(d)
   typed={i:row['values'][f]['kind'] for f,i in indices.items()}
   for i,raw in enumerate(row['cells']):
    col=d['columns'][i] if i<len(d['columns']) else {'key':f'c{i:03d}','label':'extra legacy field'}
    self.fields.insert('','end',values=(col['key']+' '+col['label'],raw,typed.get(i,'raw')))
   fields=self.session.editable(table,row);self.edit_combo['values']=fields
   if fields:self.field.set(fields[0]);self.load_value()
   self.apply_button.configure(state='normal' if fields else 'disabled')
  else:
   self.selected.configure(text='Select a record');self.edit_combo['values']=();self.apply_button.configure(state='disabled')
  self.update_status()
 def load_value(self):
  row=self.session.records[self.table.get()].get(self.selected_id());field=self.field.get()
  if row and field in row['values']:self.value.set(str(row['values'][field]['value']))
 def update_status(self):
  self.status.set(f"{len(self.records.get_children()):,} matching records | {len(self.session.changes())} draft changes")
 def apply(self):
  try:
   id=self.selected_id()
   if not id:raise ValueError('Select a record')
   self.session.edit(self.table.get(),id,self.field.get(),int(self.value.get()));self.details()
  except (ValueError,KeyError) as e:messagebox.showerror('Invalid edit',str(e),parent=self.root)
 def revert(self):
  id=self.selected_id()
  if id:self.session.revert(self.table.get(),id);self.details()
 def review(self):
  win=tk.Toplevel(self.root);win.title('Review draft changes');win.geometry('850x360')
  tree=ttk.Treeview(win,columns=('table','id','field','before','after'),show='headings')
  for name,width in [('table',130),('id',220),('field',180),('before',100),('after',100)]:tree.heading(name,text=name.title());tree.column(name,width=width)
  self.tree_scroll(win,tree)
  for row in self.session.changes():tree.insert('','end',values=row)
 def import_catalog(self):
  path=WORK/'ResourceStudioImport136'/'catalog.json'
  try:imports.open_catalog(self.root,path)
  except (ValueError,OSError,KeyError) as e:messagebox.showerror('Import catalog unavailable',str(e),parent=self.root)
 def save(self,legacy):
  parent=filedialog.askdirectory(title='Choose parent for a new isolated export folder',parent=self.root)
  if not parent:return
  name=('LegacyDraft' if legacy else 'JsonDraft')+'_'+datetime.datetime.now().strftime('%Y%m%d_%H%M%S_%f')
  dest=Path(parent)/name
  try:
   self.session.save(dest,legacy);messagebox.showinfo('Draft saved',str(dest)+'\nNo live resource was changed.',parent=self.root)
  except (ValueError,OSError,KeyError) as e:messagebox.showerror('Export blocked',str(e),parent=self.root)
def smoke(root,app):
 root.withdraw();root.update_idletasks()
 app.query.set('II_DEFAULT');root.update()
 assert app.records.get_children()==('II_DEFAULT',)
 app.records.selection_set('II_DEFAULT');app.details()
 assert 'dwCost' in app.edit_combo['values']
 app.field.set('dwCost');app.value.set('2');app.apply()
 assert app.session.changes()==[('propItem.txt','II_DEFAULT','dwCost',1,2)]
 assert len(app.fields.get_children())==173
 with tempfile.TemporaryDirectory(dir=WORK/'Evidence') as tmp:
  app.session.save(Path(tmp)/'draft',False);app.session.save(Path(tmp)/'legacy',True)
  assert (Path(tmp)/'draft/propItem.txt.json').exists()
  assert (Path(tmp)/'legacy/propItem.txt').read_bytes()!=(BASELINE/'propItem.txt').read_bytes()
 app.revert();assert not app.session.changes()
 app.table.set('propSkillAdd.csv');app.query.set('SA_CLEANHIT_L01');root.update()
 assert app.records.get_children()==('SA_CLEANHIT_L01',)
 app.records.selection_set('SA_CLEANHIT_L01');app.details()
 assert str(app.apply_button['state'])=='disabled'
 app.import_catalog();root.update()
 catalog=root.winfo_children()[-1]
 assert isinstance(catalog,tk.Toplevel) and catalog.title()=='Resource Studio | Import catalog'
 catalog.destroy()
 print('Resource Studio GUI smoke passed: search, select, edit, draft review, JSON and legacy export, revert, read-only skill field, import catalog.')
 root.destroy()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',type=Path,default=BASELINE);p.add_argument('--json-dir',type=Path,default=WORK/'Resources');p.add_argument('--smoke',action='store_true');a=p.parse_args()
 session=ResourceSession(a.source,a.json_dir);root=tk.Tk()
 if a.smoke:root.withdraw()
 app=Studio(root,session)
 if a.smoke:smoke(root,app)
 else:root.mainloop()
if __name__=='__main__':main()
