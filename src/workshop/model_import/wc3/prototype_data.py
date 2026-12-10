"""Local Warcraft encounter prototype. No summons or SC2 morphs in natural pools."""
NAMES={'wc3_ghoul':'Ghoul','wc3_cryptfiend':'Crypt Fiend','wc3_abomination':'Abomination','wc3_necromancer':'Necromancer','wc3_skeleton':'Skeleton Warrior','wc3_skeletonmage':'Skeletal Mage','wc3_scarab':'Carrion Beetle','wc3_infernal':'Infernal','wc3_deathknight':'Death Knight','wc3_lich':"Kel'Thuzad",'wc3_dreadlord':"Mal'ganis",'wc3_cryptlord':"Anub'Arak",'kerrigan':'Kerrigan','zeratul':'Zeratul','wc3_varimathras':'Varimathras','wc3_tichondrius':'Tichondrius','wc3_archimonde':'Lord Archimonde','wc3_mannoroth':'Mannoroth','wc3_doomguard':'Doom Guard','wc3_felguard':'Felguard','wc3_felhound':'Felhound','wc3_succubus':'Succubus','wc3_lichking':'Arthas - The Lich King'}
UNDEAD=['wc3_'+s for s in ['ghoul','cryptfiend','abomination','necromancer','deathknight','lich','cryptlord','lichking']]
LEGION=['wc3_'+s for s in ['dreadlord','varimathras','tichondrius','archimonde','mannoroth','doomguard','felguard','felhound','succubus']]
SUMMONS={'wc3_skeleton','wc3_skeletonmage','wc3_scarab','wc3_infernal'}
BOSSES={'wc3_deathknight','wc3_lich','wc3_cryptlord','wc3_lichking','wc3_dreadlord','wc3_varimathras','wc3_tichondrius','wc3_archimonde','wc3_mannoroth'}
DREADS={'wc3_dreadlord','wc3_varimathras','wc3_tichondrius'}

def tune(row,u,baal):
    row.update(MonType='',lUndead='1' if u in UNDEAD or u in SUMMONS-{'wc3_infernal'} else '',hUndead='',demon='1' if u in LEGION or u=='wc3_infernal' else '',MonProp='',DamageRegen='0',boss='1' if u in BOSSES else '',MinGrp='1',MaxGrp='1' if u in BOSSES else '3',Rarity='1',CannotHerald='1',CannotDesecrate='1',Velocity='5',Run='7')
    # Keep proven ThornHulk animation/AI compatibility; ranged actions run in WC3::Tick.
    row['Velocity'],row['Run']={'wc3_ghoul':('9','12'),'wc3_abomination':('2','3'),'wc3_felhound':('10','13'),'wc3_infernal':('3','4')}.get(u,('5','7'))
    for k in row:
        if k.startswith(('El1','El2','El3')):row[k]=''
    hp,damage={'wc3_ghoul':(.35,.45),'wc3_cryptfiend':(.8,.6),'wc3_abomination':(5,1.3),'wc3_necromancer':(.7,.4),'wc3_skeleton':(.4,.4),'wc3_skeletonmage':(.3,.2),'wc3_scarab':(.5,.4),'wc3_infernal':(8,1.5),'wc3_doomguard':(3,1.5),'wc3_felguard':(2,1.5),'wc3_felhound':(2.5,.75),'wc3_succubus':(.8,.3)}.get(u,(1,1))
    for suffix in ['', '(N)', '(H)']:
        row['Level'+suffix]=baal['Level'+suffix] if u in BOSSES else {'': '12','(N)':'50','(H)':'85'}[suffix]
        for stat in ['minHP','maxHP','AC','A1MinD','A1MaxD','A1TH','A2MinD','A2MaxD','A2TH']:
            key=(stat[0].upper()+stat[1:] if suffix and stat in ['minHP','maxHP'] else stat)+suffix
            if u in BOSSES:
                # HP/defense/attack values at the same level as Baal; no quest flags or quest drops.
                row[key]=str(int(baal[key] or 0)*(2 if u in DREADS or u in {'wc3_archimonde','wc3_mannoroth','wc3_lichking'} else 1))
            else:row[key]=str(max(1,round(int(row[key] or 1)*(hp if 'HP' in stat else damage if 'D' in stat else 1))))
        for res in ['Dm','Ma','Fi','Li','Co','Po']:row['Res'+res+suffix]='50' if u=='wc3_abomination' else '0'
        immunity={'wc3_dreadlord':'Fi','wc3_varimathras':'Co','wc3_tichondrius':'Li','wc3_infernal':'Fi','wc3_lich':'Co','wc3_lichking':'Co'}.get(u)
        if immunity:row['Res'+immunity+suffix]='120'
        if u=='wc3_archimonde':
            for res in ['Dm','Ma','Fi','Li','Co','Po']:row['Res'+res+suffix]='1000'
        if u=='wc3_infernal':
            row.update(El1Mode='A1',El1Type='fire');row['El1Pct'+suffix]='100';row['El1MinD'+suffix]=row['A1MinD'+suffix];row['El1MaxD'+suffix]=row['A1MaxD'+suffix]
        if u in SUMMONS:row['Exp'+suffix]='0'
    for k in row:
        if k.startswith('TreasureClass') and (u in SUMMONS or 'Quest' in k):row[k]=''
    return row
