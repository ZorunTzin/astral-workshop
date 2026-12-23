#pragma once
// Each ordinal is local to the class. Save files use stable skill IDs.
namespace Evolution {
inline constexpr const char* classes[]={"Amazon","Sorceress","Necromancer","Paladin","Barbarian","Druid","Assassin","Warlock"};
inline constexpr const char* bosses[]={"Zeratul","Kerrigan","Death Knight","Anub'arak","Kel'Thuzad","The Lich King"};
enum class Pattern { Native, PerArrow, Fan, Stream, Pair, Wall, Spiral, Ring, Burst, Well, Double, Triad, Galaxy, TargetSpiral, Converge, Prism, TripleBurst };
enum class Bolt { Magic, Fire, Ice, Spear, Spark, Poison, Quake, Thunder, Flame, Bone, Spike, Holy, Hammer, None };
struct Skill {
    unsigned id,cls;
    const char *name,*title,*effect;
    Pattern pattern;
    Bolt bolt;
    unsigned count;
    unsigned damagePct=100; // Final bonus projectile only, after its native damage snapshot.
};
inline constexpr Skill skills[]={
    {678,0,"Big Shot","Siege Battery","Four shock waves race ahead of the massive arrow.",Pattern::Stream,Bolt::Quake,4},
    {24,0,"Charged Strike","Storm Wheel","Release 4 additional Charged Strike bolts, spaced evenly around you.",Pattern::Native,Bolt::None,0},
    {11,0,"Cold Arrow","Rimewing","Cold Arrow chills for twice as long.",Pattern::Native,Bolt::None,0},
    {16,0,"Exploding Arrow","Twin Fuses","Fire 2 more explosive arrows. Each carries its own blast.",Pattern::Native,Bolt::None,0},
    {30,0,"Fend","Shieldbreaker","Fend gains 2 yards of reach and 30% more bonus damage.",Pattern::Native,Bolt::None,0},
    {7,0,"Fire Arrow","Emberwake","Two fireballs follow the burning arrow in quick succession.",Pattern::Stream,Bolt::Fire,2},
    {21,0,"Freezing Arrow","Crystal Bloom","Fire one more freezing arrow and extend its freeze by 50%.",Pattern::Native,Bolt::None,0},
    {31,0,"Glacial Orb Arrow","Whiteout","Release a spiral of twelve ice bolts as you shoot.",Pattern::Spiral,Bolt::Ice,12},
    {10,0,"Jab","Serrated Point","Each thrust of Jab gains 5% enhanced damage per skill level.",Pattern::Native,Bolt::None,0},
    {20,0,"Lightning Bolt","Tempest Fork","Throw two more lightning javelins in your volley.",Pattern::Native,Bolt::None,0},
    {35,0,"Lightning Fury","Storm Curtain","Lightning Fury can strike 5 more targets and seeks them 2 yards farther out.",Pattern::Native,Bolt::None,0},
    {34,0,"Lightning Strike","Thunderhead","Lightning Strike jumps 4 more times per chain.",Pattern::Native,Bolt::None,0},
    {6,0,"Magic Arrow","Featherfall","Fire 3 more Magic Arrows with your skill damage and synergies.",Pattern::Native,Bolt::None,0},
    {27,0,"Meteoric Arrow","Skyfire","The meteor leaves burning ground for 2 more seconds.",Pattern::Native,Bolt::None,0},
    {12,0,"Multiple Shot","Storm Front","Returning arrows retain 80% of their damage instead of 50%.",Pattern::Native,Bolt::None,0},
    {25,0,"Plague Javelin","Blight Well","Plague Javelin clouds linger 1.2 seconds longer and the volley gains a javelin.",Pattern::Native,Bolt::None,0},
    {15,0,"Poison Javelin","Pestilence","The poison trail lasts 2 more seconds and the javelin flies 40% farther.",Pattern::Native,Bolt::None,0},
    {19,0,"Pounce","Fault Line","Landing launches eight shock waves around you.",Pattern::Ring,Bolt::Quake,8},
    {22,0,"Split Arrow","Splinter Rain","Split arrows can seek their next target up to 15 yards away instead of 10.",Pattern::Native,Bolt::None,0},
    {26,0,"Strafe","Arcane Salvo","Each Strafe arrow or bolt fires a Magic Arrow at the same target.",Pattern::PerArrow,Bolt::Magic,1},
    {14,0,"Toxic Whirl","Venom Vortex","Toxic Whirl spins out 5 extra venom blades and extends their flight by 50%.",Pattern::Native,Bolt::None,0},
    {59,1,"Blizzard","Hail Crown","Blizzard lasts 6 seconds instead of 4. Ice continues falling over the same area.",Pattern::Native,Bolt::None,0},
    {53,1,"Chain Lightning","Storm Relay","Chain Lightning jumps 3 more times and searches 20% farther for targets.",Pattern::Native,Bolt::None,0},
    {38,1,"Charged Bolt","Forked Current","Charged Bolt releases 6 extra bolts, up to 30 per cast.",Pattern::Native,Bolt::None,0},
    {49,1,"Coming Storm","Eye of the Storm","Coming Storm keeps its combo stacks for 3 extra seconds after a hit.",Pattern::Native,Bolt::None,0},
    {41,1,"Conflagration","Solar Flare","Reduce the base cooldown of Conflagration from 10 to 7 seconds.",Pattern::Native,Bolt::None,0},
    {47,1,"Fire Ball","Ember Split","Cast 2 additional Fire Balls with the same damage and explosion as the original.",Pattern::Native,Bolt::None,0},
    {51,1,"Fire Wall","Cinder Gate","Fire Wall burns for 2 more seconds and spreads farther to both sides.",Pattern::Native,Bolt::None,0},
    {64,1,"Frozen Orb","Frozen Galaxy","A star fires 8 ice bolts every half second for 4 seconds. One star at a time.",Pattern::Galaxy,Bolt::Ice,8},
    {55,1,"Glacial Spike","Frost Petals","Glacial Spike freezes enemies within a 2-yard wider radius.",Pattern::Native,Bolt::None,0},
    {62,1,"Hydra","Threefold Flame","Hydras last 3 seconds longer. The limit rises by 3 heads.",Pattern::Native,Bolt::None,0},
    {45,1,"Ice Blast","Permafrost","Ice Blast freezes for 75% longer and fires an extra shard.",Pattern::Native,Bolt::None,0},
    {56,1,"Meteor","Starfall","Meteor strikes a 2-yard wider area and its flames burn for another second.",Pattern::Native,Bolt::None,0},
    {48,1,"Nova","Aftershock","Release two more rings of ten lightning arcs.",Pattern::Double,Bolt::Spark,10},
    {42,1,"Static Field","Overload","Static Field reaches 4 yards farther. Its life threshold stays unchanged.",Pattern::Native,Bolt::None,0},
    {54,1,"Teleport","Rift Shock","Eight lightning arcs radiate from your landing point.",Pattern::Ring,Bolt::Spark,8},
    {86,2,"Attract","Dead Center","Attract draws enemies from 4 yards farther away and lasts 50% longer.",Pattern::Native,Bolt::None,0},
    {68,2,"Bone Armor","Ivory Guard","Bone Armor absorbs 50% more physical damage, including synergy bonuses.",Pattern::Native,Bolt::None,0},
    {88,2,"Bone Prison","Closing Jaws","Bone Prison segments have 75% more life, counting base life and synergies.",Pattern::Native,Bolt::None,0},
    {84,2,"Bone Spear","Rib Cage","Two extra bone spears split off at a narrow angle.",Pattern::Fan,Bolt::Spear,2},
    {93,2,"Bone Spirit","Haunting","Three piercing bone spears follow your aim.",Pattern::Stream,Bolt::Spear,3},
    {78,2,"Bone Wall","Palisade","Bone Wall adds 2 segments per side and gains 100 percentage points of bonus life.",Pattern::Native,Bolt::None,0},
    {81,2,"Confuse","Delirium","Confuse lasts twice as long. Its radius increases by 2 yards.",Pattern::Native,Bolt::None,0},
    {74,2,"Corpse Explosion","Grave Splinters","Corpse Explosion deals 90-140% of corpse life instead of 70-120%.",Pattern::Native,Bolt::None,0},
    {87,2,"Decrepify","Winter of Ages","Decrepify builds its penalties 50% faster. The maximum stays the same.",Pattern::Native,Bolt::None,0},
    {82,2,"Elemental Marks","Prismatic Seal","Elemental Marks last 6 more seconds and cover an extra 3.3 yards of radius.",Pattern::Native,Bolt::None,0},
    {77,2,"Infection","Virulence","Infection starts in a 4-yard radius instead of 1.3 yards.",Pattern::Native,Bolt::None,0},
    {91,2,"Lower Resist","Elemental Breach","Lower Resist removes an additional 8 percentage points of resistance.",Pattern::Native,Bolt::None,0},
    {66,2,"Plague","Black Bloom","Plague covers 50% more radius, rounded up to the next subtile.",Pattern::Native,Bolt::None,0},
    {83,2,"Poison Volley","Rotting Volley","Poison Volley fires 3 extra poison spikes.",Pattern::Native,Bolt::None,0},
    {92,2,"Poison Nova","Death Spiral","Poison Nova spreads 50% farther. Its poison lasts an extra second.",Pattern::Native,Bolt::None,0},
    {73,2,"Poison Strike","Viper's Nest","Nine poison bolts erupt around the enemy you strike.",Pattern::Burst,Bolt::Poison,9},
    {76,2,"Soul Harvest","Soul Reap","Soul Harvest increases healing from its orbs by 40%, up to the existing cap.",Pattern::Native,Bolt::None,0},
    {67,2,"Teeth","Jawbone","Release 8 extra Teeth, up to 32 per cast.",Pattern::Native,Bolt::None,0},
    {112,3,"Blessed Hammer","Cathedral Bells","Eight more hammers sweep out in a spiral.",Pattern::Spiral,Bolt::Hammer,8},
    {107,3,"Charge","Breach","Charge moves faster and gains 100 percentage points of bonus damage.",Pattern::Native,Bolt::None,0},
    {121,3,"Fist of the Heavens","Divine Wrath","Fist of the Heavens releases 6 more Holy Bolts and reaches 2 yards farther.",Pattern::Native,Bolt::None,0},
    {101,3,"Holy Bolt","Guiding Light","Fire 2 extra Holy Bolts in addition to those granted by equipment.",Pattern::Native,Bolt::None,0},
    {96,3,"Sacrifice","Blood Tithe","Sacrifice costs no life and gains 75 percentage points of bonus damage.",Pattern::Native,Bolt::None,0},
    {116,3,"Shield Throw","Sun Shield","Your shield ricochets 3 more times and seeks new targets 2 yards farther away.",Pattern::Native,Bolt::None,0},
    {97,3,"Smite","Judgement","A shield hit drives five shock waves forward.",Pattern::Fan,Bolt::Quake,5},
    {111,3,"Vengeance","Trinity","Launch a fireball, a glacial spike and a lightning bolt.",Pattern::Triad,Bolt::Fire,3},
    {106,3,"Zeal","Radiant Blades","Zeal delivers 2 additional strikes per attack sequence, up to 7.",Pattern::Native,Bolt::None,0},
    {126,4,"Bash","Bonecrusher","Bash adds 6 physical damage per skill level before damage multipliers.",Pattern::Native,Bolt::None,0},
    {152,4,"Berserk","Sundering Rage","Berserk halves the time your defense is down and adds 80% enhanced damage.",Pattern::Native,Bolt::None,0},
    {144,4,"Carnage","Shrapnel","Carnage creates a second tornado on each hit.",Pattern::Native,Bolt::None,0},
    {141,4,"Chasm Break","Fracture","Six shock waves burst from the target point.",Pattern::Burst,Bolt::Quake,6},
    {147,4,"Frenzy","Twin Strike","Frenzy lasts 5 more seconds and grants an extra 10% attack speed.",Pattern::Native,Bolt::None,0},
    {140,4,"Ground Stomp","Stone Circle","Ground Stomp delivers 3 extra pulses per use.",Pattern::Native,Bolt::None,0},
    {130,4,"Howl","Thunderous Roar","Howl fires 4 more sound waves that travel 50% farther.",Pattern::Native,Bolt::None,0},
    {143,4,"Leap Attack","Crater","Leap Attack gains 50 percentage points of leap speed and 30% more bonus damage on landing.",Pattern::Native,Bolt::None,0},
    {137,4,"Quake","Seismic Echo","Three shock waves follow the original quake, each nine frames apart.",Pattern::Stream,Bolt::Quake,3},
    {139,4,"Tectonic Slam","Magma Rift","Tectonic Slam sends 4 more rocks into the impact area.",Pattern::Native,Bolt::None,0},
    {134,4,"Unstoppable Force","Landslide","Five parallel shock waves accompany the boulder.",Pattern::Wall,Bolt::Quake,5},
    {154,4,"War Cry","War Drums","War Cry reaches 50% farther as its sound wave expands.",Pattern::Native,Bolt::None,0},
    {151,4,"Whirlwind","Razor Wind","A hit flings eight barbs around you as you spin.",Pattern::Ring,Bolt::Bone,8},
    {136,4,"Winter's Gambit","Ice Shards","Release 3 extra winter projectiles. Their chill lasts 1.5 times as long.",Pattern::Native,Bolt::None,0},
    {232,5,"Feral Rage","Wild Hunt","Feral Rage can store 2 more charges. Charges last 8 seconds longer.",Pattern::Native,Bolt::None,0},
    {225,5,"Firestorm","Cinder Trail","Firestorm creates 2 extra streams of flame that travel farther.",Pattern::Native,Bolt::None,0},
    {234,5,"Fissure","Mantle Break","Fissure opens a vent every 4 frames instead of 6 in the same area.",Pattern::Native,Bolt::None,0},
    {248,5,"Fury","Pack Frenzy","Fury delivers one extra strike. Each strike gains 60% enhanced damage.",Pattern::Native,Bolt::None,0},
    {233,5,"Maul","Avalanche","Maul stores one more charge and stuns for an additional second.",Pattern::Native,Bolt::None,0},
    {229,5,"Molten Boulder","Eruption","The boulder leaves a trail of fire that burns 2 seconds longer.",Pattern::Native,Bolt::None,0},
    {238,5,"Rabies","Contagion","A bite sends eight poison bolts out around you.",Pattern::Ring,Bolt::Poison,8},
    {243,5,"Shock Wave","Mountain's Roar","Two extra shock waves flank the blow.",Pattern::Pair,Bolt::Quake,2},
    {240,5,"Storm Seeds","Squall","Launch 2 additional Storm Seeds that burst on contact.",Pattern::Native,Bolt::None,0},
    {245,5,"Tornado","Cyclone","Cast twin Tornadoes instead of one.",Pattern::Native,Bolt::None,0},
    {242,5,"Toxic Fangs","Venom Spray","Toxic Fangs lowers the target's poison resistance by 15 more percentage points.",Pattern::Native,Bolt::None,0},
    {244,5,"Volcano","Lava Lake","Volcano erupts for 3 more seconds and spreads lava 2 yards farther.",Pattern::Native,Bolt::None,0},
    {230,5,"Winter's Grasp","Polar Night","Winter's Grasp keeps dealing damage inside the cone for 2 extra seconds.",Pattern::Native,Bolt::None,0},
    {266,6,"ATMG Sentry","Crossfire","ATMG Sentry fires 25% faster and carries 20 more rounds.",Pattern::Native,Bolt::None,0},
    {274,6,"Blades of Ice","Crystal Talons","Eight ice bolts erupt around the enemy you strike.",Pattern::Burst,Bolt::Ice,8,60},
    {261,6,"Charged Bolt Sentry","Live Wire","Your sentries fire 3 more charged bolts with each shot.",Pattern::Native,Bolt::None,0},
    {269,6,"Claws of Thunder","Arc Lash","A claw hit releases three bolts of lightning.",Pattern::Fan,Bolt::Thunder,3},
    {260,6,"Dragon Flight","Thunder Landing","Dragon Flight reaches 4 yards farther and gains 120% enhanced damage on landing.",Pattern::Native,Bolt::None,0},
    {270,6,"Dragon Tail","Dragon's Breath","A kick launches four fireballs in a fan.",Pattern::Fan,Bolt::Fire,4},
    {255,6,"Dragon Talon","Raptor Claw","Dragon Talon adds one kick and 15 percentage points of knockback against bosses.",Pattern::Native,Bolt::None,0},
    {251,6,"Fire Blast","Shrapnel Bomb","Fire Blast gains 2 yards of explosion radius.",Pattern::Native,Bolt::None,0},
    {259,6,"Fists of Fire","Burning Knuckles","The flames left by Fists of Fire burn twice as long.",Pattern::Native,Bolt::None,0},
    {272,6,"Flameburst Sentry","Firewheel","Flameburst Sentry gains 30 attack and cast speed and shorter pauses between volleys.",Pattern::Native,Bolt::None,0},
    {273,6,"Glacial Burst Sentry","Ice Crown","Glacial Burst Sentry fires 2 more volleys and chills for 50% longer.",Pattern::Native,Bolt::None,0},
    {256,6,"Gravity Trap","Singularity","Gravity Trap pulls enemies every 2 seconds instead of every 3.",Pattern::Native,Bolt::None,0},
    {253,6,"Ice Barrage","Icefall","Seven ice bolts sweep forward in a line.",Pattern::Wall,Bolt::Ice,7},
    {271,6,"Lightning Sentry","Storm Grid","Lightning Sentry fires 3 more shots. Its bolts travel 40% farther.",Pattern::Native,Bolt::None,0},
    {275,6,"Omnislash","Shadow Needles","Omnislash adds 4 slashes to each flurry.",Pattern::Native,Bolt::None,0},
    {280,6,"Phoenix Strike","Phoenix Crown","Meteor flames last 1 second longer. Release 8 lightning bolts instead of 6, or 4 extra ice bolts.",Pattern::Native,Bolt::None,0},
    {264,6,"Snowlash Sentry","Cold Snap","Snowlash fires 2 more ice bolts per volley and seeks enemies 2 yards farther away.",Pattern::Native,Bolt::None,0},
    {254,6,"Tiger Strike","Tiger Claw","Tiger Strike gains 35% more bonus damage per charge.",Pattern::Native,Bolt::None,0},
    {262,6,"Wake of Fire","Ashen Wake","Wake of Fire sentries keep firing for 4 more shots.",Pattern::Native,Bolt::None,0},
    {402,7,"Abyss","Event Horizon","Abyss opens a 2-yard wider rift and recovers in 20% less time.",Pattern::Native,Bolt::None,0},
    {401,7,"Apocalypse","Doomsday","Apocalypse covers 2 extra yards and lowers fire resistance by 5 more points.",Pattern::Native,Bolt::None,0},
    {390,7,"Blade Warp","Cutting Edge","Blade Warp strikes twice at its destination.",Pattern::Native,Bolt::None,0},
    {391,7,"Cleave","Hollow Arc","Cleave gains 2 yards of range and sweeps a wider arc, up to a full circle.",Pattern::Native,Bolt::None,0},
    {388,7,"Echoing Strike","Fractured Echo","Twin bone spears accompany your weapon echoes.",Pattern::Pair,Bolt::Spear,2},
    {384,7,"Eldritch Blast","Witchlight","Eldritch Blast steals 5 more percentage points of life and mana.",Pattern::Native,Bolt::None,0},
    {398,7,"Flame Wave","Burning Horizon","Flame Wave grows 2 flames wider on each side and ignites 5 frames earlier.",Pattern::Native,Bolt::None,0},
    {395,7,"Miasma Bolt","Black Thorn","Miasma Bolt gains one projectile and its clouds last another second.",Pattern::Native,Bolt::None,0},
    {399,7,"Miasma Chain","Chain Reaction","Miasma Chain releases 4 more bolts from the chain.",Pattern::Native,Bolt::None,0},
    {392,7,"Mirrored Blades","Phantom Cut","Mirrored Blades creates an additional mirror and attacks 10% faster.",Pattern::Native,Bolt::None,0},
    {394,7,"Ring of Fire","Infernal Halo","Two more rings of nine flames expand from you.",Pattern::Double,Bolt::Flame,9},
    {400,7,"Sigil: Death","Last Rites","Sigil of Death covers 2 extra yards. Its execution thresholds stay unchanged.",Pattern::Native,Bolt::None,0},
};
constexpr const Skill* at(unsigned cls,unsigned index) {
    for(auto& skill:skills)if(skill.cls==cls&&index--==0)return &skill;
    return nullptr;
}
constexpr unsigned slot(unsigned cls,unsigned id){
    unsigned index=0;
    for(auto& skill:skills)if(skill.cls==cls){
        if(skill.id==id)return 1u<<index;
        ++index;
    }
    return 0;
}
constexpr const Skill* find(unsigned id){
    for(auto& skill:skills)if(skill.id==id)return &skill;
    return nullptr;
}
}
