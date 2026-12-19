#pragma once
#include <cstddef>
extern "C" {
struct lua_State;typedef int(*CF)(lua_State*);
int lua_gettop(lua_State*);void lua_settop(lua_State*,int);int lua_type(lua_State*,int);
void lua_pushcclosure(lua_State*,CF,int);void lua_getfield(lua_State*,int,const char*);void lua_setfield(lua_State*,int,const char*);
void lua_pushboolean(lua_State*,int);void lua_pushinteger(lua_State*,int);void lua_pushnumber(lua_State*,double);
void lua_pushstring(lua_State*,const char*);void lua_pushlstring(lua_State*,const char*,size_t);void lua_pushnil(lua_State*);
int lua_toboolean(lua_State*,int);int lua_tointeger(lua_State*,int);double lua_tonumber(lua_State*,int);
const char* lua_tolstring(lua_State*,int,size_t*);void lua_rawgeti(lua_State*,int,int);size_t lua_objlen(lua_State*,int);
int luaL_checkinteger(lua_State*,int);int luaL_optinteger(lua_State*,int,int);double luaL_checknumber(lua_State*,int);double luaL_optnumber(lua_State*,int,double);
const char* luaL_checklstring(lua_State*,int,size_t*);const char* luaL_optlstring(lua_State*,int,const char*,size_t*);
int lua_pcall(lua_State*,int,int,int);lua_State* lua_newthread(lua_State*);int luaL_ref(lua_State*,int);
int luaL_error(lua_State*,const char*,...);void* lua_newuserdata(lua_State*,size_t);void* lua_touserdata(lua_State*,int);
void lua_createtable(lua_State*,int,int);int lua_setmetatable(lua_State*,int);
lua_State* luaL_newstate();void luaL_openlibs(lua_State*);int luaL_loadfile(lua_State*,const char*);void lua_close(lua_State*);
}
#define LUA_TSTRING 4
#define lua_isfunction(l,i) (lua_type(l,i)==6)
#define lua_pop(l,n) lua_settop(l,-(n)-1)
#define lua_register(l,k,f) (lua_pushcclosure(l,f,0),lua_setglobal(l,k))
#define lua_getglobal(l,k) lua_getfield(l,-10002,k)
#define lua_setglobal(l,k) lua_setfield(l,-10002,k)
#define lua_tostring(l,i) lua_tolstring(l,i,nullptr)
#define luaL_checkstring(l,i) luaL_checklstring(l,i,nullptr)
#define luaL_optstring(l,i,d) luaL_optlstring(l,i,d,nullptr)
#define lua_rawlen lua_objlen
#define lua_geti lua_rawgeti
