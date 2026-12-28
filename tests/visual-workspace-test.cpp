#include "../src/visual-workspace.h"
#include <cassert>
#include <filesystem>

int main(){
    using namespace visualgroups;
    wchar_t parent[MAX_PATH]{},unique[MAX_PATH]{};
    assert(GetTempPathW(MAX_PATH,parent));
    assert(GetTempFileNameW(parent,L"oot",0,unique));
    assert(DeleteFileW(unique)&&CreateDirectoryW(unique,nullptr));
    storage::Store store(unique);
    const auto word=documentKey(0,L"C:\\Fixtures\\Research.docx");
    const auto sameWord=documentKey(0,L"c:/fixtures/research.docx");
    const auto excel=documentKey(1,L"C:\\Fixtures\\Research.xlsx");
    const auto slides=documentKey(2,L"https://example.test/Slides.pptx");
    const auto temporary=newTemporaryKey();
    assert(known(word)&&word==sameWord&&word!=excel&&excel!=slides&&isTemporary(temporary));
    assert(!known(documentKey(0,L"Document1")));
    Workspace first,second;
    assert(first.commit(store,[&](auto& data){return data.create(word,L"研究 & Review");}));
    const auto group=first.group(word);
    assert(group!=0);
    assert(second.commit(store,[&](auto& data){return data.assign(excel,group)&&data.assign(temporary,group);}));
    assert(first.commit(store,[&](auto& data){
        auto config=data.editDetails(group);
        if(!config)return false;
        config->color=3;
        config->collapsed=true;
        data.order({temporary,excel,word});
        return true;
    }));
    assert(second.refresh(store)&&second.group(temporary)==group&&second.position(word)==3);
    assert(second.commit(store,[&](auto& data){return data.propagate(temporary,slides,true);}));
    Workspace restarted;
    assert(restarted.refresh(store)&&restarted.group(temporary)==0&&restarted.group(slides)==group);
    assert(restarted.find(group)->collapsed&&restarted.find(group)->color==3);
    assert(restarted.find(group)->name==L"研究 & Review"&&restarted.position(slides)==1);
    assert(restarted.find(group)->pin==Pin::none&&restarted.pinnedFiles(group,0).empty());
    const std::wstring wordPath=L"C:\\Fixtures\\Research.docx",excelPath=L"C:\\Fixtures\\Research.xlsx";
    assert(restarted.commit(store,[&](auto& data){
        assert(!data.rememberPinnedFile(word,0,wordPath));
        assert(data.setPin(group,Pin::startup));
        assert(!data.rememberPinnedFile(word,1,wordPath));
        assert(!data.rememberPinnedFile(slides,2,L"https://example.test/Slides.pptx"));
        return data.rememberPinnedFile(word,0,wordPath)&&data.rememberPinnedFile(excel,1,excelPath);
    }));
    assert(second.refresh(store)&&second.find(group)->pin==Pin::startup);
    assert(second.pinnedFiles(group,0)==std::vector<std::wstring>{wordPath});
    assert(second.pinnedFiles(group,1)==std::vector<std::wstring>{excelPath});
    assert(second.pinnedFiles(group,2).empty());
    assert(restarted.commit(store,[&](auto& data){return data.setPin(group,Pin::none);}));
    assert(second.refresh(store)&&second.find(group)->pin==Pin::none&&second.pinnedFiles(group,0).empty());
    for(const auto& entry:store.read(L"visual-groups.ini"))assert(entry.second.count(L"pinnedPath")==0);
    assert(restarted.commit(store,[&](auto& data){return data.dissolve(group);}));
    assert(!restarted.find(group)&&!restarted.group(word)&&!restarted.group(excel)&&!restarted.group(slides));

    assert(store.update(L"visual-groups.ini",[](auto& data){data[L"metadata"][L"schemaVersion"]=L"999";}));
    assert(!restarted.commit(store,[&](auto& data){return data.create(word,L"Do not overwrite");}));
    assert(store.read(L"visual-groups.ini").at(L"metadata").at(L"schemaVersion")==L"999");
    std::filesystem::remove_all(unique);
}
