#pragma once
namespace Ailments {
// Only genuine player actions get a tag. Delayed custom ground effects copy
// the tag when cast and restore it only around their private impact.
struct Tag {unsigned owner=~0u;int skill=0;};
inline thread_local Tag manual{},custom{};
inline bool casting(void* u,int id){
 return u&&manual.skill==id&&manual.owner==static_cast<unsigned*>(u)[2];
}
struct Impact {
 Tag previous;
 Impact(unsigned owner,int id,bool direct):previous(custom){custom=direct?Tag{owner,id}:Tag{};}
 ~Impact(){custom=previous;}
};
}
