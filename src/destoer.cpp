#include <destoer/destoer.h>



namespace destoer
{



void print_line(const String& filename,u32 line)
{
    // this is slow, but we are about to terminate anyways
    // when this is used
    FILE *fp = fopen(filename.buf,"r");

    if(!fp)
    {
        printf("could not open file %s for error printing\n",filename.buf);
        return;
    }

    // NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
    std::array<char,512> buf = {};
    for(u32 i = 0; i < line; i++)
    {   
        if(!fgets(buf.data(),static_cast<s32>(buf.size() - 2),fp))
        {
            break;
        }
    }

    fclose(fp);

    printf("%s\n",buf.data());    
}





#include "stl-helpers.cpp"
#include "alloc.cpp"
#include "string.cpp"
#include "bit_set.cpp"

// read entire file into string buf
std::pair<StringBuffer,b32> read_str_buf(const String &filename)
{
    FILE* fp = fopen(filename.buf,"rb");

    StringBuffer buf;

    // file is invalid dont bother
    if(!fp)
    {
        return {buf,true};
    }

    // get the file len
    fseek(fp, 0, SEEK_END);
    const u32 len = ftell(fp); 
    fseek(fp, 0, SEEK_SET); 

    // allocate an appropriately sized buffer
    // and read the whole file out
    resize(buf,len + 1);
    (void)fread(buf.data,len,1,fp);

    buf[len] = '\0';

    fclose(fp);
    return {buf,false};
}

}
