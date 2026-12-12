// Included inside namespace kt. All Java references belong to the local frame.
inline bool drawNative(Choice const& choice,char32_t cp,Mask& pixels) {
    auto vm=cocos2d::JniHelper::getJavaVM();
    JNIEnv* e=nullptr;
    if(!vm || vm->GetEnv(reinterpret_cast<void**>(&e),JNI_VERSION_1_6)!=JNI_OK || e->ExceptionCheck()) return false;
    if(e->PushLocalFrame(32)<0) { e->ExceptionClear(); return false; }
    struct Frame {
        JNIEnv* e;
        ~Frame() { if(e->ExceptionCheck()) e->ExceptionClear(); e->PopLocalFrame(nullptr); }
    } frame{e};
    auto bitmap=e->FindClass("android/graphics/Bitmap");
    if(!bitmap) return false;
    auto config=e->FindClass("android/graphics/Bitmap$Config");
    if(!config) return false;
    auto canvas=e->FindClass("android/graphics/Canvas");
    if(!canvas) return false;
    auto paint=e->FindClass("android/graphics/Paint");
    if(!paint) return false;
    auto type=e->FindClass("android/graphics/Typeface");
    if(!type) return false;
    auto rgba=e->GetStaticFieldID(config,"ARGB_8888","Landroid/graphics/Bitmap$Config;");
    if(!rgba) return false;
    auto fmt=e->GetStaticObjectField(config,rgba);
    if(!fmt || e->ExceptionCheck()) return false;
    auto create=e->GetStaticMethodID(bitmap,"createBitmap","(IILandroid/graphics/Bitmap$Config;)Landroid/graphics/Bitmap;");
    if(!create) return false;
    auto surface=e->CallStaticObjectMethod(bitmap,create,width,height,fmt);
    if(e->ExceptionCheck() || !surface) return false;
    auto initCanvas=e->GetMethodID(canvas,"<init>","(Landroid/graphics/Bitmap;)V");
    if(!initCanvas) return false;
    auto c=e->NewObject(canvas,initCanvas,surface);
    if(e->ExceptionCheck() || !c) return false;
    auto initPaint=e->GetMethodID(paint,"<init>","(I)V");
    if(!initPaint) return false;
    auto p=e->NewObject(paint,initPaint,1);
    if(e->ExceptionCheck() || !p) return false;
    jobject face=nullptr;
    if (!choice.file.empty()) {
        // Drawing runs on the game thread. Retain at most one file-backed face.
        static std::filesystem::path last;
        static jobject cached=nullptr;
        if (cached && last==choice.file) face=cached;
        else {
            auto make=e->GetStaticMethodID(type,"createFromFile","(Ljava/lang/String;)Landroid/graphics/Typeface;");
            if (!make) return false;
            auto path=choice.file.u16string();
            auto name=e->NewString(reinterpret_cast<jchar const*>(path.data()),static_cast<jsize>(path.size()));
            if (!name) return false;
            face=e->CallStaticObjectMethod(type,make,name);
            if(e->ExceptionCheck() || !face) return false;
            if(cached) e->DeleteGlobalRef(cached);
            cached=e->NewGlobalRef(face);
            last=choice.file;
        }
    } else {
        auto make=e->GetStaticMethodID(type,"create","(Ljava/lang/String;I)Landroid/graphics/Typeface;");
        if(!make) return false;
        // Android family aliases use ASCII. Never send arbitrary UTF-8 to NewStringUTF.
        if (!std::all_of(choice.name.begin(),choice.name.end(),[](unsigned char v){return v>=32 && v<127;})) return false;
        auto name=e->NewStringUTF(choice.name.c_str());
        if(!name) return false;
        face=e->CallStaticObjectMethod(type,make,name,choice.bold?1:0);
    }
    if(e->ExceptionCheck() || !face) return false;
    auto setFace=e->GetMethodID(paint,"setTypeface","(Landroid/graphics/Typeface;)Landroid/graphics/Typeface;");
    if(!setFace) return false;
    e->CallObjectMethod(p,setFace,face);
    if(e->ExceptionCheck()) return false;
    auto setSize=e->GetMethodID(paint,"setTextSize","(F)V");
    if(!setSize) return false;
    e->CallVoidMethod(p,setSize,float(em));
    if(e->ExceptionCheck()) return false;
    auto measure=e->GetMethodID(paint,"measureText","(Ljava/lang/String;)F");
    if(!measure) return false;
    jchar ch=static_cast<jchar>(cp);
    auto text=e->NewString(&ch,1);
    if(!text) return false;
    auto advance=e->CallFloatMethod(p,measure,text);
    if(e->ExceptionCheck()) return false;
    auto draw=e->GetMethodID(canvas,"drawText","(Ljava/lang/String;FFLandroid/graphics/Paint;)V");
    if(!draw) return false;
    e->CallVoidMethod(c,draw,text,(width-advance)*0.5f,height*0.5f+em*0.35f,p);
    if(e->ExceptionCheck()) return false;
    auto read=e->GetMethodID(bitmap,"getPixels","([IIIIIII)V");
    if(!read) return false;
    auto colors=e->NewIntArray(width*height);
    if(!colors) return false;
    e->CallVoidMethod(surface,read,colors,0,width,0,0,width,height);
    if(e->ExceptionCheck()) return false;
    std::array<jint,width*height> buf{};
    e->GetIntArrayRegion(colors,0,width*height,buf.data());
    if(e->ExceptionCheck()) return false;
    for(size_t i=0;i<pixels.size();++i) pixels[i]=static_cast<uint32_t>(buf[i])>>24;
    return visible(pixels);
}
