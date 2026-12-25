"""Run from the repo root to refresh the figures and table from examples/summary.csv."""
import csv
from pathlib import Path
from xml.etree import ElementTree as ET

ink, muted, teal, blue, amber = '#142c42','#486176','#00776c','#345581','#ffd78b'
def begin(title, subtitle, height):
    global svg
    svg = ET.Element('svg', xmlns='http://www.w3.org/2000/svg', viewBox=f'0 0 960 {height}',
                     width='960', height=str(height))
    ET.SubElement(svg,'title').text = title
    box(0,0,960,height,'#f7fafc')
    label(32,43,title,26,ink,'start',700)
    label(32,74,subtitle,17,muted,'start')

def box(x,y,w,h,c):
    ET.SubElement(svg,'rect',x=str(x),y=str(y),width=str(w),height=str(h),fill=c)

def label(x,y,s,size=16,color=ink,anchor='middle',weight=400):
    ET.SubElement(svg,'text',x=str(x),y=str(y),fill=color,
        style=f'font:{weight} {size}px Arial, sans-serif;text-anchor:{anchor}').text=str(s)

def save(name):
    ET.ElementTree(svg).write('examples/'+name+'.svg', encoding='utf-8')

begin('Three tickets, three ways to load the fryer',
      'A arrives at 0 s, B at 14 s and C at 28 s. Each takes one slot. Every batch cooks for 180 s.',395)
box(32,99,20,15,amber)
label(61,112,'Waiting to batch',15,muted,'start')
box(218,99,20,15,blue)
label(247,112,'Frying',15,muted,'start')
label(858,112,'Mean time',16,ink,'middle',700)
for t in range(0,361,60):
    x=174+1.6*t
    box(x,135,1,178,'#d3dfe7')
    label(x,335,f'{t} s',14,muted)
for i,(name,start,batches,mean) in enumerate([
    ('Immediate',0,['A','B + C'],286),('Fixed 15 s',15,['A + B','C'],241),
    ('Reset 15 s',43,['A + B + C'],209)]):
    y=141+i*62
    label(32,y+27,name,18,ink,'start',700)
    box(174,y,start*1.6,42,amber)
    for j,items in enumerate(batches):
        left=start+180*j
        box(174+left*1.6,y,287,42,teal if i==2 else blue)
        label(174+(left+90)*1.6,y+27,f'{items}   ·   {left}–{left+180} s',16,'white','middle',700)
    label(858,y+28,f'{mean} s',20,teal if i==2 else ink,'middle',700)
label(32,374,'Reset timer deadlines move from 15 s to 29 s to 43 s. All three tickets finish at 223 s.',17,teal,'start',700)
save('timeline')

with open('examples/summary.csv') as f:
    rows={(int(r['tickets_h']),r['policy'],int(r['wait_s'])):r for r in csv.DictReader(f)}
begin('How much time does the 15-second reset add?',
      'Reset minus immediate dispatch, in seconds per ticket. Bars show approximate 95% confidence intervals.',405)
label(32,120,'Tickets/h',16,ink,'start',700)
label(775,120,'Mean change [95% CI]',16,ink,'start',700)
def pos(t): return 351+49*t
for t in range(-4,9,2):
    box(pos(t),136,2 if t==0 else 1,180,ink if t==0 else '#cedae3')
    label(pos(t),339,str(t),15,muted)
for i,rate in enumerate([12,36,56,72]):
    r=rows[rate,'reset',15]
    d,lo,hi=[float(r[k]) for k in ('delta_mean_s','low95_s','high95_s')]
    y=156+46*i
    c=blue if lo>0 else teal
    label(62,y+6,rate,18,ink,'middle',700)
    box(pos(lo),y-2,pos(hi)-pos(lo),4,c)
    for v in [lo,hi]: box(pos(v)-1,y-8,2,16,c)
    ET.SubElement(svg,'circle',cx=str(pos(d)),cy=str(y),r='6',fill=c)
    label(775,y+6,f'{d:+.2f} [{lo:.2f}, {hi:.2f}]',15,ink,'start')
label(155,379,'← Reset faster',16,teal,'start',700)
label(743,379,'Immediate faster →',16,blue,'end',700)
save('turnaround')

table=['| Policy | Mean (s) | Mean shift P95 (s) | Late | Cycles/shift | Basket fill |',
       '|---|---:|---:|---:|---:|---:|']
for p,w,name in [('immediate',0,'Immediate'),('fixed',15,'Fixed 15 s'),('reset',15,'Reset 15 s'),('adaptive',15,'Adaptive'),('full',0,'Full basket')]:
    r=rows[36,p,w]
    values=[f'{float(r[k]):.2f}'+('%' if k.endswith('pct') else '') for k in ('mean_s','p95_s','late_pct','cycles','fill_pct')]
    table.append('| '+' | '.join([name]+values)+' |')
path=Path('README.md')
before, rest=path.read_text().split('<!-- table -->')
after=rest.split('<!-- end table -->')[1]
path.write_text(before+'<!-- table -->\n\n'+'\n'.join(table)+'\n\n<!-- end table -->'+after)
