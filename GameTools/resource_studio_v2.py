
"""Resource Studio 002: verified positional field inspector."""
import argparse
from pathlib import Path
import tkinter as tk
from resource_studio import Studio,ResourceSession,BASELINE,WORK
import resource_schema as schema
class SchemaSession(ResourceSession):
 def __init__(self,source=BASELINE,json_dir=WORK/'Resources'):
  super().__init__(source,json_dir);self.schema=schema.load_schema(self.docs)
 def label(self,table,row):
  if table=='propSkillAdd.csv':return super().label(table,row)
  m=schema.TRIPLE.fullmatch(row['cells'][2].strip())
  return m[2] if m else super().label(table,row)
 def inspect(self,table,id):
  return schema.inspect_row(self.schema,table,self.records[table][id],self.defs)
class SchemaStudio(Studio):
 def __init__(self,root,session):
  super().__init__(root,session)
  root.title('FlyFF Resource Studio | Schema Inspector 002')
  self.fields.heading('field',text='Legacy label / loader destination')
  self.fields.heading('raw',text='Original field text')
  self.fields.heading('kind',text='Typed interpretation')
  self.fields.column('field',width=340)
  self.fields.column('kind',width=220)
 def details(self):
  super().details()
  id=self.selected_id()
  if not id:return
  self.fields.delete(*self.fields.get_children())
  for x in self.session.inspect(self.table.get(),id):
   dest=x['destination'] or '(not consumed)'
   legacy=x['legacy_label']
   label=x['key']+' '+(legacy if legacy==dest else legacy+' -> '+dest)
   if x['role']=='consumed_comment':label+=' [consumed only]'
   self.fields.insert('','end',values=(label,x['raw'],schema.display_value(x)))
def smoke(root,app):
 root.withdraw();app.query.set('MI_DEFAULT');app.table.set('propMover.txt');app.refresh();root.update()
 app.records.selection_set('MI_DEFAULT');app.details()
 vals=[app.fields.item(i,'values') for i in app.fields.get_children()]
 assert len(vals)==93
 assert any('dwHorizontalRate -> dwAtk4' in x[0] for x in vals)
 assert any('dwVirtType1 -> dwVirtItem[1]' in x[0] for x in vals)
 assert any('[consumed only]' in x[0] for x in vals)
 app.table.set('propItem.txt');app.query.set('II_DEFAULT');app.refresh();root.update()
 app.records.selection_set('II_DEFAULT');app.details()
 assert app.session.label('propItem.txt',app.session.records['propItem.txt']['II_DEFAULT'])=='Default'
 app.field.set('dwCost');app.value.set('2');app.apply()
 assert app.session.changes()==[('propItem.txt','II_DEFAULT','dwCost',1,2)]
 assert next(x for x in app.session.inspect('propItem.txt','II_DEFAULT') if x['destination']=='dwCost')['value']==2
 app.revert();assert not app.session.changes()
 app.table.set('propSkillAdd.csv');app.query.set('SA_GVURTIALLA_L02');app.refresh();root.update()
 app.records.selection_set('SA_GVURTIALLA_L02');app.details()
 assert any(x['kind']=='empty_csv' for x in app.session.inspect('propSkillAdd.csv','SA_GVURTIALLA_L02'))
 assert str(app.apply_button['state'])=='disabled'
 print('Schema Studio smoke passed: destination labels, symbol/empty-field views, edit/revert and read-only skill data.')
 root.destroy()
def main():
 p=argparse.ArgumentParser();p.add_argument('--source',type=Path,default=BASELINE);p.add_argument('--json-dir',type=Path,default=WORK/'Resources');p.add_argument('--smoke',action='store_true');a=p.parse_args()
 session=SchemaSession(a.source,a.json_dir);root=tk.Tk()
 if a.smoke:root.withdraw()
 app=SchemaStudio(root,session)
 if a.smoke:smoke(root,app)
 else:root.mainloop()
if __name__=='__main__':main()
