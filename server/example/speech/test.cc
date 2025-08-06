#include "../../third/include/aip-cpp-sdk/speech.h"

void asr(aip::Speech& client)
{
    // 无可选参数调用接口
    std::string file_content;
    aip::get_file_content("./16k.pcm", &file_content);

    Json::Value result = client.recognize(file_content, "pcm", 16000, aip::null);
    if (result["err_no"].asInt() != 0) {
        std::cout << result["err_msg"].asString() << std::endl;
        return;
    }

    std::cout << result["result"][0].asString() << std::endl;
}

int main()
{
    std::string app_id = "119554924";
    std::string api_key = "0LJ9T2LyewSIZlhgC7b9wZiZ";
    std::string secret_key = "RN9Wtfx0sm5XWXJfTvsPE3FcNv4T3TOK";

    aip::Speech client(app_id, api_key, secret_key);

    asr(client);
    return 0;
}