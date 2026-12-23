"""Apply per-character evolution formulas to both rulesets. Run with a mod root.
The helper rows have no action or class. A stock loader evaluates them as zero.
Never allocate a new item stat, or touch a character's permanent skill levels.
"""
import argparse, json
from pathlib import Path

# Optional title, F9 description, fields. Prefix another row with its ID for
# monster-side sentry skills. M = missile. D = the base skill's tooltip.
# @ is the existing formula and # is the player's 0/1 unlock.
changes = {}
def rule(sid,title,description,**fields):
    assert sid not in changes
    changes[sid]=(title,description,fields)

# Amazon
rule(24,'','Release 4 additional Charged Strike bolts, spaced evenly around you.',calc1='@+4*#')
rule(11,'','Cold Arrow chills for twice as long.',ELenSymPerCalc='@+100*#')
rule(16,'','Fire 2 more explosive arrows. Each carries its own blast.',calc1='@+2*#')
rule(30,'','Fend gains 2 yards of reach and 30% more bonus damage.',aurarangecalc='@+3*#',calc5='@*(100+30*#)/100')
rule(21,'','Fire one more freezing arrow and extend its freeze by 50%.',calc1='@+#',ELenSymPerCalc='@+50*#')
rule(20,'','Throw two more lightning javelins in your volley.',calc1='@+2*#')
rule(35,'','Lightning Fury can strike 5 more targets and seeks them 2 yards farther out.',calc1='@+5*#',aurarangecalc='@+3*#')
rule(34,'','Lightning Strike jumps 4 more times per chain.',calc2='@+4*#')
rule(6,'','Fire 3 more Magic Arrows with your skill damage and synergies.',calc1='@+3*#')
rule(27,'','The meteor leaves burning ground for 2 more seconds.',M891_Range='@+50*#')
rule(12,'','Returning arrows retain 80% of their damage instead of 50%.',D_dsc2calca3='@+30*#')
rule(25,'','Plague Javelin clouds linger 1.2 seconds longer and the volley gains a javelin.',M221_Range='@+30*#',calc1='@+#')
rule(15,'','The poison trail lasts 2 more seconds and the javelin flies 40% farther.',M39_Range='@+50*#',M38_Range='@+10*#')
rule(22,'','Split arrows can seek their next target up to 15 yards away instead of 10.')
rule(26,'','Each Strafe arrow or bolt fires a Magic Arrow at the same target.')
# Sorceress
rule(59,'','Blizzard lasts 6 seconds instead of 4. Ice continues falling over the same area.',M158_Range='@+50*#',D_dsc2calca1='100+50*#')
rule(53,'','Chain Lightning jumps 3 more times and searches 20% farther for targets.',calc1='@+3*#',aurarangecalc='@+4*#',D_desccalca3='clc1')
rule(38,'','Charged Bolt releases 6 extra bolts, up to 30 per cast.',calc1='@+6*#')
rule(49,'','Coming Storm keeps its combo stacks for 3 extra seconds after a hit.')
rule(41,'','Reduce the base cooldown of Conflagration from 10 to 7 seconds.',localdelay='max(1,(250-75*#)*100/(100+stat(\'ws_tree_channel\'.accr)))',D_desccalca5='max(1,(250-75*#)*100/(100+stat(\'ws_tree_channel\'.accr)))')
rule(47,'','Cast 2 additional Fire Balls with the same damage and explosion as the original.',calc1='@+2*#',D_desccalca3='clc1')
rule(51,'','Fire Wall burns for 2 more seconds and spreads farther to both sides.',M69_Range='@+50*#',M68_Range='@+4*#',D_dsc2calca1='90+50*#')
rule(55,'','Glacial Spike freezes enemies within a 2-yard wider radius.',aurarangecalc='@+3*#',D_dsc2calca1='rng*2')
rule(62,'','Hydras last 3 seconds longer. The limit rises by 3 heads.',calc1='@+75*#',petmax='@+3*#',D_dsc2calca1='clc1')
rule(45,'','Ice Blast freezes for 75% longer and fires an extra shard.',ELenSymPerCalc='@+75*#',calc1='@+#',D_desccalca4='clc1')
rule(56,'','Meteor strikes a 2-yard wider area and its flames burn for another second.',calc1='@+3*#',aurarangecalc='@+3*#',M240_Range='@+25*#',D_dsc2calca2='clc1*2')
rule(42,'','Static Field reaches 4 yards farther. Its life threshold stays unchanged.',aurarangecalc='@+6*#',D_desccalca1='rng*2')
# Necromancer
rule(86,'','Attract draws enemies from 4 yards farther away and lasts 50% longer.',aurarangecalc='@+6*#',auralencalc='@*(2+#)/2',D_desccalca1='len',D_dsc2calca2='rng*2')
rule(68,'','Bone Armor absorbs 50% more physical damage, including synergy bonuses.',aurastatcalc1='(@/256)*(256+128*#)',aurastatcalc2='(@/256)*(256+128*#)',D_desccalca2='@*(2+#)/2')
rule(88,'','Bone Prison segments have 75% more life, counting base life and synergies.',calc1='(100+@)*(4+3*#)/4-100',D_desccalca2='clc1')
rule(78,'','Bone Wall adds 2 segments per side and gains 100 percentage points of bonus life.',calc1='@+100*#',calc2='@+#',D_desccalca1='clc1')
rule(81,'','Confuse lasts twice as long. Its radius increases by 2 yards.',auralencalc='@*(1+#)',aurarangecalc='@+3*#',D_desccalca1='len',D_desccalca2='rng*2')
rule(74,'','Corpse Explosion deals 90-140% of corpse life instead of 70-120%.',calc1='@+20*#',calc2='@+20*#',D_dsc2calca1='clc1',D_dsc2calcb1='clc2')
rule(87,'','Decrepify builds its penalties 50% faster. The maximum stays the same.',calc4='@*(2+#)/2',D_desccalca2='clc4')
rule(82,'','Elemental Marks last 6 more seconds and cover an extra 3.3 yards of radius.',auralencalc='@+150*#',aurarangecalc='@+5*#',D_desccalca1='len')
rule(77,'','Infection starts in a 4-yard radius instead of 1.3 yards.',aurarangecalc='@+4*#',D_dsc2calca2='rng*2')
rule(91,'','Lower Resist removes an additional 8 percentage points of resistance.',**{'aurastatcalc'+str(i):'@-8*#' for i in range(1,7)},D_desccalca3='ast1')
rule(66,'','Plague covers 50% more radius, rounded up to the next subtile.',aurarangecalc='@+((@+1)/2)*#',D_dsc2calca2='rng*2')
rule(83,'','Poison Volley fires 3 extra poison spikes.',calc1='@+3*#')
rule(76,'','Soul Harvest increases healing from its orbs by 40%, up to the existing cap.',calc4='@*(100+40*#)/100',D_desccalca3='min(10000,clc4)')
rule(67,'','Release 8 extra Teeth, up to 32 per cast.',calc1='@+8*#')
# Paladin
rule(107,'','Charge moves faster and gains 100 percentage points of bonus damage.',calc2='@+75*#',calc1='@+100*#',D_desccalca1='clc1',D_ddam_calc1='clc1')
rule(121,'','Fist of the Heavens releases 6 more Holy Bolts and reaches 2 yards farther.',calc4='@+6*#',aurarangecalc='@+3*#')
rule(101,'','Fire 2 extra Holy Bolts in addition to those granted by equipment.',calc1='@+2*#')
rule(96,'','Sacrifice costs no life and gains 75 percentage points of bonus damage.',calc2='@*(1-#)',calc1='@+75*#',D_dsc2calca1='clc2',D_desccalca1='clc1',D_ddam_calc1='clc1')
rule(116,'','Your shield ricochets 3 more times and seeks new targets 2 yards farther away.',calc1='@+3*#',aurarangecalc='@+3*#')
rule(106,'','Zeal delivers 2 additional strikes per attack sequence, up to 7.',calc1='@+2*#',D_desccalca3='clc1')
# Barbarian
rule(152,'','Berserk halves the time your defense is down and adds 80% enhanced damage.',calc1='@+80*#',calc2='@/(1+#)',auralencalc='@/(1+#)',D_desccalca1='clc2')
rule(144,'','Carnage creates a second tornado on each hit.',calc1='@+#')
rule(147,'','Frenzy lasts 5 more seconds and grants an extra 10% attack speed.',auralencalc='@+125*#',aurastatcalc2='@+10*#',D_desccalcb2='@+10*#',D_desccalca2='@+10*#')
rule(140,'','Ground Stomp delivers 3 extra pulses per use.',D_desccalca1='@+3*#')
rule(130,'','Howl fires 4 more sound waves that travel 50% farther.',calc1='@+4*#',M148_Range='@+4*#')
rule(139,'','Tectonic Slam sends 4 more rocks into the impact area.',calc1='@+4*#')
rule(154,'','War Cry reaches 50% farther as its sound wave expands.',M235_Range='@+8*#')
rule(136,'','Release 3 extra winter projectiles. Their chill lasts 1.5 times as long.',calc1='@+3*#',ELenSymPerCalc='@+50*#')
# Druid
rule(232,'','Feral Rage can store 2 more charges. Charges last 8 seconds longer.',calc2='@+2*#',auralencalc='@+200*#',D_dsc2calca3='len')
rule(225,'','Firestorm creates 2 extra streams of flame that travel farther.',calc1='@+2*#',M458_Range='@+8*#')
rule(234,'','Fissure opens a vent every 4 frames instead of 6 in the same area.',calc2='@-2*#')
rule(248,'','Fury delivers one extra strike. Each strike gains 60% enhanced damage.',calc1='@+#',calc2='@+60*#',D_ddam_calc1='clc2')
rule(233,'','Maul stores one more charge and stuns for an additional second.',calc2='@+#',aurastatcalc2='@+25*#',D_desccalca1='@+25*#')
rule(229,'','The boulder leaves a trail of fire that burns 2 seconds longer.',M455_Range='@+50*#')
rule(240,'','Launch 2 additional Storm Seeds that burst on contact.',D_desccalca5='@+2*#')
rule(245,'','Cast twin Tornadoes instead of one.',calc1='@+#')
rule(244,'','Volcano erupts for 3 more seconds and spreads lava 2 yards farther.',M479_Range='@+75*#',M480_Range='@+75*#',aurarangecalc='@+3*#')
rule(230,'','Winter\'s Grasp keeps dealing damage inside the cone for 2 extra seconds.',D_desccalca5='@+2*#')
# Assassin
rule(266,'','ATMG Sentry fires 25% faster and carries 20 more rounds.',D_desccalca3='@+20*#')
rule(261,'','Your sentries fire 3 more charged bolts with each shot.',calc1='@+3*#',S306_calc1='@+3*#')
rule(255,'','Dragon Talon adds one kick and 15 percentage points of knockback against bosses.',calc1='@+#',calc3='min(100,@+15*#)',D_desccalca3='clc1')
rule(251,'','Fire Blast gains 2 yards of explosion radius.',aurarangecalc='@+3*#',D_dsc2calca1='rng*2')
rule(259,'','The flames left by Fists of Fire burn twice as long.',M557_Range='@*(1+#)')
rule(272,'','Flameburst Sentry gains 30 attack and cast speed and shorter pauses between volleys.')
rule(273,'','Glacial Burst Sentry fires 2 more volleys and chills for 50% longer.',calc4='@+2*#',S485_calc4='@+2*#',ELenSymPerCalc='@+50*#')
rule(256,'','Gravity Trap pulls enemies every 2 seconds instead of every 3.')
rule(271,'','Lightning Sentry fires 3 more shots. Its bolts travel 40% farther.',calc4='@+3*#',S313_calc4='@+3*#',M526_Range='@+10*#')
rule(264,'','Snowlash fires 2 more ice bolts per volley and seeks enemies 2 yards farther away.',S486_calc1='@+2*#',S486_aurarangecalc='@+3*#',D_desccalca3='@+2*#')
rule(254,'','Tiger Strike gains 35% more bonus damage per charge.',calc1='@*(100+35*#)/100',D_desccalca1='3*clc1',D_desccalca2='2*clc1',D_desccalca3='clc1')
rule(262,'','Wake of Fire sentries keep firing for 4 more shots.',calc4='@+4*#',S281_calc4='@+4*#')
# Warlock
rule(401,'','Apocalypse covers 2 extra yards and lowers fire resistance by 5 more points.',aurarangecalc='@+3*#',aurastatcalc1='@-5*#')
rule(390,'','Blade Warp strikes twice at its destination.',calc5='@+#')
rule(391,'','Cleave gains 2 yards of range and sweeps a wider arc, up to a full circle.',calc5='min(30,@+6*#)',calc7='@+3*#')
rule(384,'','Eldritch Blast steals 5 more percentage points of life and mana.',calc1='@+5*#',calc2='@+5*#')
rule(398,'','Flame Wave grows 2 flames wider on each side and ignites 5 frames earlier.',calc1='@+2*#',calc2='@-5*#',D_desccalca3='clc1*2+1')
rule(395,'','Miasma Bolt gains one projectile and its clouds last another second.',calc1='@+#',M705_Range='@+25*#',D_dsc2calca1='@+25*#')
rule(399,'','Miasma Chain releases 4 more bolts from the chain.',calc4='@+4*#')
rule(392,'','Mirrored Blades creates an additional mirror and attacks 10% faster.',calc5='@+#',calc3='@+10*#')
rule(400,'','Sigil of Death covers 2 extra yards. Its execution thresholds stay unchanged.',aurarangecalc='@+3*#',M701_Radius='@+3*#',M688_Radius='@+3*#',M704_Radius='@+3*#')
# Other signature attacks and charge releases
rule(10,'','Each thrust of Jab gains 5% enhanced damage per skill level.',calc1='@+5*lvl*#')
rule(14,'','Toxic Whirl spins out 5 extra venom blades and extends their flight by 50%.',calc1='@+5*#',M1075_Range='@+8*#',D_dsc2calca1='clc1')
rule(126,'','Bash adds 6 physical damage per skill level before damage multipliers.',calc2='@+6*lvl*#',D_ddam_calc2='clc2',D_desccalca1='clc2')
rule(143,'','Leap Attack gains 50 percentage points of leap speed and 30% more bonus damage on landing.',calc2='@+50*#',calc1='@*(100+30*#)/100')
rule(92,'','Poison Nova spreads 50% farther. Its poison lasts an extra second.',M118_Range='@+15*#',ELenSymPerCalc='@+50*#')
rule(242,'','Toxic Fangs lowers the target\'s poison resistance by 15 more percentage points.',aurastatcalc1='@-15*#',D_desccalca6='@-15*#')
rule(260,'','Dragon Flight reaches 4 yards farther and gains 120% enhanced damage on landing.',aurarangecalc='@+6*#',calc1='@+120*#')
rule(275,'','Omnislash adds 4 slashes to each flurry.',D_desccalca3='@+4*#')
rule(280,'','Meteor flames last 1 second longer. Release 8 lightning bolts instead of 6, or 4 extra ice bolts.',M567_Range='@+25*#',prgcalc2='@-2*#',prgcalc3='@+4*#')
rule(402,'','Abyss opens a 2-yard wider rift and recovers in 20% less time.',calc1='@+3*#',localdelay='max(1,(25-5*#)*100/(100+stat(\'ws_tree_channel\'.accr)))',D_dsc2calca2='max(1,(25-5*#)*100/(100+stat(\'ws_tree_channel\'.accr)))',M709_Radius='@+3*#',M715_Radius='@+3*#',D_dsc2calca1='@+3*#')

# Fixed helper IDs so later additions never renumber deployed skills or affect
# hotkeys. The public skill IDs and the F9 save format never change.
def helper_ids():
    ordered=(6,10,11,12,14,15,16,20,21,24,25,27,30,34,35,38,41,42,45,47,51,53,55,56,59,62,66,67,68,74,76,77,78,81,82,83,86,87,88,91,92,96,101,106,107,116,121,126,130,136,139,143,144,147,152,154,225,229,230,232,233,234,240,242,244,245,248,251,254,255,259,260,261,262,264,271,273,275,280,384,390,391,392,395,398,399,400,401,402,140,266)
    assert len(ordered)==len(set(ordered)) and set(ordered)=={sid for sid,(_,_,f) in changes.items() if f}
    return {sid:733+n for n,sid in enumerate(ordered)}

def apply(folder,check=False):
    """Edit only formula fields. Preserve empty cells, order, BOM and newlines."""
    ids=helper_ids()
    base=json.loads(Path(__file__).with_name('evolution_base.json').read_text(encoding='utf-8'))
    tables={}
    for name,key in [('skills','*Id'),('skilldesc','skilldesc'),('missiles','*ID')]:
        path=folder/(name+'.txt')
        text=path.read_bytes().decode('utf-8')
        lines=text.splitlines()
        header=lines[0].lstrip('\ufeff').split('\t')
        rows=[l.split('\t') for l in lines[1:]]
        by={row[header.index(key)]:row for row in rows if len(row)>header.index(key)}
        tables[name]=(header,rows,by,lines[0],text,path)
    sh,srows,skills,*_=tables['skills']
    for sid,helper in ids.items():
        name='Workshop Evo '+str(sid)
        row=skills.get(str(helper))
        if row is None:
            assert helper==max(int(i) for i in skills if i.isdigit())+1
            row=['']*len(sh)
            for k,v in [('skill',name),('*Id',str(helper)),('calc4','0'),('*eol','0')]:row[sh.index(k)]=v
            srows.append(row)
            skills[str(helper)]=row
        assert row[0]==name and row[sh.index('calc4')]=='0' and not row[sh.index('charclass')]
        desc=skills[str(sid)][sh.index('skilldesc')]
        flag="skill('"+name+"'.clc4)"
        for field,expr in changes[sid][2].items():
            source=base[str(sid)][field]
            key,table=str(sid),'skills'
            if '_' in field:
                dest,field=field.split('_',1)
                if dest=='D':table,key,field='skilldesc',desc,field.replace('_',' ')
                else:table,key=('skills' if dest[0]=='S' else 'missiles'),dest[1:]
            head,_,lookup,*_=tables[table]
            row=lookup[key]
            index=head.index(field)
            old=row[index]
            val=expr.replace('@','('+(source or '0')+')').replace('#',flag)
            assert val.count('(')==val.count(')') and len(val)<255,(sid,field,val)
            if old not in (source,val):
                raise ValueError(f'{path} {key} {field} changed: {old!r}, expected {source!r} or {val!r}')
            row[index]=val
    for head,rows,by,first,text,path in tables.values():
        newline='\r\n' if '\r\n' in text else '\n'
        out=newline.join([first]+['\t'.join(r) for r in rows])+(newline if text.endswith('\n') else '')
        if check:assert text==out,path
        elif text!=out:path.write_bytes(out.encode('utf-8'))

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('root',type=Path)
    parser.add_argument('--check',action='store_true')
    a=parser.parse_args()
    for folder in ('data/global/excel','data/global/excel/base'):apply(a.root/folder,a.check)
    h=Path(__file__).parent/'combat/evolution_bindings.h'
    ids=helper_ids()
    content=('// Generated by evolution_tuning.py. Ordered by hidden formula skill ID.\n'
        'constexpr unsigned firstFormula='+str(min(ids.values()))+';\n'
        'constexpr unsigned formulaOwners[]={'+','.join(map(str,ids))+'};\n')
    if a.check:assert h.read_text()==content
    else:h.write_text(content)
    print('PASS:',len(ids),'F9 formula bindings in each ruleset')
if __name__=='__main__':main()
