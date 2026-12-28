#pragma once
#include "storage.h"
#include "visual-groups.h"

namespace visualgroups {
inline constexpr unsigned projectedScope=1;
DocumentKey documentKey(unsigned host,const std::wstring& path);
DocumentKey newTemporaryKey();
COLORREF groupColor(unsigned color,bool dark);

struct Placement {
    Id group=0,position=0;
    unsigned touched=0;
    unsigned host=0;
    std::wstring pinnedPath;
};

// An atomic workspace snapshot shared by the Office processes of this user.
// Only explicitly pinned groups retain local document paths for reopening.
class Workspace {
    std::map<Id,Group> groups;
    std::map<DocumentKey,Placement> placements;
    Id next=1;
    unsigned revision=0;
    static bool decode(const storage::Ini&,Workspace&);
    storage::Ini encode()const;
    void compact();
public:
    Id group(const DocumentKey&)const;
    Id position(const DocumentKey&)const;
    const Group* find(Id)const;
    const std::map<Id,Group>& all()const{return groups;}
    bool create(const DocumentKey&,std::wstring);
    bool assign(const DocumentKey&,Id);
    bool dissolve(Id);
    void order(const std::vector<DocumentKey>&);
    void resetOrder(const std::vector<DocumentKey>&);
    bool propagate(const DocumentKey& previous,const DocumentKey& current,bool move);
    bool setPin(Id,Pin);
    bool needsPinnedFile(const DocumentKey&,const std::wstring&)const;
    bool rememberPinnedFile(const DocumentKey&,unsigned host,const std::wstring&);
    std::vector<std::wstring> pinnedFiles(Id,unsigned host)const;
    Group* editDetails(Id);
    bool refresh(const storage::Store&);
    bool commit(const storage::Store&,const std::function<bool(Workspace&)>&);
};
}
