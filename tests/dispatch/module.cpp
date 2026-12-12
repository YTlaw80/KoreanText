#include <KoreanText/API.hpp>
using namespace korean_text;
static const APIv1 table{nullptr, nullptr, [] {return true;}, nullptr, nullptr, [] {return std::string("한글");}};
static const APIv1 oldTable=table;
extern "C" __attribute__((visibility("default"))) void publish(bool legacy) {
    Query(legacy ? legacyEventID : eventID).listen([legacy](APIv1 const** out) {
        *out=legacy ? &oldTable : &table;
        return geode::ListenerResult::Stop;
    }).leak();
}
