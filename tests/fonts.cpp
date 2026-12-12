#include "../src/font-library.hpp"
#include <iostream>
#include <set>
#include <vector>
int main(int argc,char** argv) {
    kt::Mask pixels{};
    std::set<uint64_t> seen;
    for(auto preset:kt::presets) {
        auto face=kt::select(preset);
        uint64_t checksum=0;
        for (auto cp:std::u32string_view(U"한글연습용가힣")) {
            if(!kt::render(face,cp,pixels)) {
                std::cerr<<"Missing glyph in "<<preset<<" U+"<<std::hex<<int(cp)<<"\n";
                return 1;
            }
            for(auto a:pixels) checksum=checksum*131+a;
        }
        seen.insert(checksum);
        std::cout<<preset<<" "<<checksum<<"\n";
    }
    if (!kt::render(kt::select("Custom","NoSuchFont-KTTest"),U'한',pixels)) return 2;
    if (kt::render(kt::select("Custom"),0x110000,pixels)) return 3;
    if (kt::select("Custom")!=kt::select(kt::presets[0])) return 4;
#if defined(__APPLE__)
    if (seen.size()<3) return 5;
#endif
    auto names=kt::installed();
    std::cout<<names.size()<<" installed fonts or aliases\n";
    if (argc==3) {
        namespace fs=std::filesystem;
        fs::path test=argv[2];
        if(!fs::create_directory(test)) return 6;
        auto source=test/u8"한글 테스트.TTF";
        kt::copyNew(argv[1],source);
        auto dir=test/"fonts";
        fs::create_directory(dir);
        std::ofstream(dir/source.filename())<<"do not overwrite";
        auto key=kt::importFile(source,dir);
        if (key!="file:한글 테스트 (2).TTF" || kt::importFile(source,dir)!=key ||
            fs::file_size(dir/source.filename())!=16 || kt::imported(dir).size()!=2) return 7;
        fs::remove(source);
        auto choice=kt::resolve(key,"",dir);
        if (choice.file.empty() || !kt::supportsKorean(choice) ||
            !kt::drawNative(choice,U'한',pixels) || !kt::drawNative(choice,U'글',pixels)) return 8;
        if (kt::resolve(key,"",test/"other")!=kt::select(kt::presets[0]) ||
            kt::fontName("../test.ttf") || kt::fontName("..\\test.ttf") || kt::fontName("x.ttc")) return 9;
        try { kt::importFile(dir/source.filename(),dir); return 10; }
        catch (std::runtime_error const&) {}
        std::cout<<"Passed file import, duplicate, collision, UTF-8, rendering and fallback checks\n";
    }
    std::cout<<"Passed system font checks, "<<seen.size()<<" distinct renderings\n";
}
