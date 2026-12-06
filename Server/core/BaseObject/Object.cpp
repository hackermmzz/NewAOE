#include "Object.h"
#include "Server/core/Module/Player/Player.h"

#include <new>
#include <utility>

U64 Object::globalSNIndex=1;	//给全局对象分配SN

// [FIX 功能] 原来只初始化 SN，playerID/teamID/sort/type/vision 全靠派生类逐个赋值；
// Human 的构造顺序是“先 setPos、后设 type”，setPos 里会用未初始化的 type 查碰撞盒表。
// crashBox 是 union，也没有构造任何成员。这里全部给出确定初值。
Object::Object()
    : playerID(-1)
    , teamID(-1)
    , sort(-1)
    , type(-1)
    , SN(globalSNIndex++)
    , name()
    , detail_pos()
    , block_pos()
    , vision(0)
{
    new (&crashBoxCircle) CrashBox_Circle(IVec2(), 0);
}

I32 Object::getSort(){return sort;}
I32 Object::getType(){return type;}
IVec2 Object::getBlockPos(){return block_pos;}
IVec2 Object::getDetailPos(){return detail_pos;}
string Object::getName(){return name;}
I32 Object::getVision(){return vision;}
U64 Object::getglobalNum(){return SN;}
U64 Object::getSN(){return SN;}

void Object::setPos(const IVec2&pos){
    detail_pos = pos;
    //坐标换算用整数除法：不经过定点数，精度与性能都更稳
    block_pos.x=detail_pos.x/BlockSideDetail;
    block_pos.y=detail_pos.y/BlockSideDetail;

    // [FIX 功能] type 还没定下来（构造期间是 -1）时不建盒：
    // 用 -1 查表只会得到“半径 0”，等派生类设好 type 会再建一次。
    if(type >= 0){
        rebuildCrashBox();
    }
}

void Object::changeType(I32 newType){
    if(type == newType){return;}
    type = newType;
    //名称、视野都跟具体类型绑着
    name = ObjectBaseValue::getObjectName(sort,newType);
    vision = ObjectBaseValue::getBasicVision(sort,newType);
    //血量/攻防/速度等按新类型重算，再按新类型重建碰撞盒
    refresh();
    rebuildCrashBox();
}

void Object::rebuildCrashBox(){
    const std::pair<I32,I32> box = ObjectBaseValue::getCrashBox(sort,type);
    if(box.first == static_cast<I32>(BOX_RECT)){
        new (&crashBoxRect) CrashBox_Rect(detail_pos,box.second,box.second);
    }else{
        new (&crashBoxCircle) CrashBox_Circle(detail_pos,box.second);
    }
}

bool Object::checkCrash(const Object*obj){
    if(obj == nullptr){return false;}
    //联合体不记录当前是圆还是矩形，两边都按基础数值表的口径来判断
    const bool thisIsRect =ObjectBaseValue::getCrashBox(sort,type).first == static_cast<I32>(BOX_RECT);
    const bool otherIsRect =ObjectBaseValue::getCrashBox(obj->sort,obj->type).first == static_cast<I32>(BOX_RECT);
    if(thisIsRect){
        return otherIsRect ? crashBoxRect.IsCrash(obj->crashBoxRect) : crashBoxRect.IsCrash(obj->crashBoxCircle);
    }
    return otherIsRect ? crashBoxCircle.IsCrash(obj->crashBoxRect) : crashBoxCircle.IsCrash(obj->crashBoxCircle);
}

void Object::tick(){/*待完成*/}

void Object::setBelong(I32 playerID,I32 teamID){
    if(playerID>=0)this->playerID = playerID;
    if(teamID>=0)this->teamID = teamID;
}

std::pair<I32,I32> Object::getBelong(){return std::make_pair(playerID,teamID);}
void Object::refresh(){return;}
