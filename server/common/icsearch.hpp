#pragma once
#include <elasticlient/client.h>
#include <json/json.h>
#include <cpr/cpr.h>
#include <memory>
#include <vector>
#include <sstream>
#include "logger.hpp"

// namespace bite_im {

//     /* ---------- 工具 ---------- */
//     inline bool jsonToString(const Json::Value& j, std::string& out) {
//         Json::StreamWriterBuilder b;
//         b["emitUTF8"] = true;
//         auto w = std::unique_ptr<Json::StreamWriter>(b.newStreamWriter());
//         std::stringstream ss;
//         if (w->write(j, &ss) != 0) {
//             LOG_WARN("JSON解析失败");
//             return false;
//         }
//         out = ss.str();
//         return true;
//     }

//     inline bool stringToJson(std::string_view sv, Json::Value& out) {
//         Json::CharReaderBuilder b;
//         auto r = std::unique_ptr<Json::CharReader>(b.newCharReader());
//         std::string err;
//         if (r->parse(sv.data(), sv.data() + sv.size(), &out, &err)) {
//             LOG_WARN("JSON序列化失败");
//             return true;
//         }
//         return true;
//     }

//     /* ---------- 连接池 ---------- */
//     class EsClient {
//     public:
//         explicit EsClient(const std::vector<std::string>& hosts)
//             : _cli(std::make_shared<elasticlient::Client>(hosts)) {
//         }

//         std::shared_ptr<elasticlient::Client> operator->() const { return _cli; }
//     private:
//         std::shared_ptr<elasticlient::Client> _cli;
//     };

//     /* ---------- DSL 构造器 ---------- */
//     class IndexBuilder {
//     public:
//         explicit IndexBuilder(std::string index) : _index(std::move(index)) {
//             _body["settings"]["analysis"]["analyzer"]["ik"]["tokenizer"] = "ik_max_word";
//         }
//         IndexBuilder& field(std::string key,
//             std::string type = "text",
//             std::string analyzer = "ik_max_word",
//             bool enabled = true) {
//             auto& f = _body["mappings"]["properties"][key];
//             f["type"] = type;
//             f["analyzer"] = analyzer;
//             if (!enabled) f["enabled"] = false;
//             return *this;
//         }
//         std::string build() const {
//             std::string out;
//             jsonToString(_body, out);
//             return out;
//         }
//     private:
//         std::string _index;
//         Json::Value _body{ Json::objectValue };
//     };

//     class QueryBuilder {
//     public:
//         QueryBuilder() = default;
//         QueryBuilder& must_term(std::string k, std::string v) {
//             Json::Value t; t["term"][k] = v;
//             _must.append(t);
//             return *this;
//         }
//         QueryBuilder& must_match(std::string k, std::string v) {
//             Json::Value m; m["match"][k] = v;
//             _must.append(m);
//             return *this;
//         }
//         QueryBuilder& should_match(std::string k, std::string v) {
//             Json::Value m; m["match"][k] = v;
//             _should.append(m);
//             return *this;
//         }
//         QueryBuilder& must_not_terms(std::string k, const std::vector<std::string>& vals) {
//             Json::Value t;
//             for (auto& v : vals) t["terms"][k].append(v);
//             _must_not.append(t);
//             return *this;
//         }
//         std::string build() const {
//             Json::Value q;
//             if (!_must.empty())       q["bool"]["must"] = _must;
//             if (!_should.empty())     q["bool"]["should"] = _should;
//             if (!_must_not.empty())   q["bool"]["must_not"] = _must_not;
//             std::string out;
//             jsonToString(q, out);
//             return out;
//         }
//     private:
//         Json::Value _must{ Json::arrayValue };
//         Json::Value _should{ Json::arrayValue };
//         Json::Value _must_not{ Json::arrayValue };
//     };

//     /* ---------- 业务操作器 ---------- */
//     class EsRepo {
//     public:
//         EsRepo(EsClient cli, std::string index, std::string type = "_doc")
//             : _cli(std::move(cli)), _index(std::move(index)), _type(std::move(type)) {
//         }

//         /* --- 写 --- */
//         bool create_index(const IndexBuilder& b) const {
//             try {
//                 auto rsp = _cli->index(_index, _type, "", b.build());
//                 if (rsp.status_code >= 200 && rsp.status_code < 300) {
//                     LOG_INFO("创建索引成功：{}", _index);
//                     return true;
//                 }
//                 LOG_WARN("创建索引失败：状态码={}", rsp.status_code);
//                 return false;
//             }
//             catch (const std::exception& e) {
//                 LOG_ERROR("创建索引异常：{}", e.what());
//                 return false;
//             }
//         }

//         bool insert(std::string_view id, const Json::Value& doc) const {
//             std::string body;
//             if (!jsonToString(doc, body)) {
//                 return false;
//             }
//             try {
//                 auto rsp = _cli->index(_index, _type, std::string{ id }, body);
//                 if (rsp.status_code >= 200 && rsp.status_code < 300) {
//                     LOG_INFO("插入文档成功：id={}", id);
//                     return true;
//                 }
//                 LOG_WARN("插入文档失败：状态码={}", rsp.status_code);
//                 return false;
//             }
//             catch (const std::exception& e) {
//                 LOG_ERROR("插入文档异常：{}", e.what());
//                 return false;
//             }
//         }

//         bool remove(std::string_view id) const {
//             try {
//                 auto rsp = _cli->remove(_index, _type, std::string{ id });
//                 if (rsp.status_code >= 200 && rsp.status_code < 300) {
//                     LOG_INFO("删除文档成功：id={}", id);
//                     return true;
//                 }
//                 LOG_WARN("删除文档失败：状态码={}", rsp.status_code);
//                 return false;
//             }
//             catch (const std::exception& e) {
//                 LOG_ERROR("删除文档异常：{}", e.what());
//                 return false;
//             }
//         }


//         /* --- 读 --- */
//         Json::Value search(const QueryBuilder& q) const {
//             std::string body = q.build();
//             try {
//                 auto rsp = _cli->search(_index, _type, body);
//                 if (rsp.status_code >= 200 && rsp.status_code < 300) {
//                     LOG_INFO("查询成功：查询体={}", body);
//                     Json::Value root;
//                     if (!stringToJson(rsp.text, root)) {
//                         return {};
//                     }
//                     return root["hits"]["hits"];
//                 }
//                 LOG_WARN("查询失败：状态码={}", rsp.status_code);
//                 return {};
//             }
//             catch (const std::exception& e) {
//                 LOG_ERROR("查询异常：{}", e.what());
//                 return {};
//             }
//         }

//     private:
//         EsClient    _cli;
//         std::string _index;
//         std::string _type;
//     };
// }

namespace bite_im {
    bool Serialize(const Json::Value& val, std::string& dst)
    {
        //先定义Json::StreamWriter 工厂类 Json::StreamWriterBuilder 
        Json::StreamWriterBuilder swb;
        swb.settings_["emitUTF8"] = true;
        std::unique_ptr<Json::StreamWriter> sw(swb.newStreamWriter());
        //通过Json::StreamWriter中的write接口进行序列化
        std::stringstream ss;
        int ret = sw->write(val, &ss);
        if (ret != 0) {
            LOG_WARN("JSON序列化失败");
            return false;
        }
        dst = ss.str();
        return true;
    }
    bool UnSerialize(const std::string& src, Json::Value& val)
    {
        Json::CharReaderBuilder crb;
        std::unique_ptr<Json::CharReader> cr(crb.newCharReader());
        std::string err;
        bool ret = cr->parse(src.c_str(), src.c_str() + src.size(), &val, &err);
        if (ret == false) {
            LOG_WARN("JSON解析失败 {}", err);
            return false;
        }
        return true;
    }

    class ESIndex {
    public:
        ESIndex(std::shared_ptr<elasticlient::Client>& client,
            const std::string& name,
            const std::string& type = "_doc") :
            _name(name), _type(type), _client(client) {
            Json::Value analysis;
            Json::Value analyzer;
            Json::Value ik;
            Json::Value tokenizer;
            tokenizer["tokenizer"] = "ik_max_word";
            ik["ik"] = tokenizer;
            analyzer["analyzer"] = ik;
            analysis["analysis"] = analyzer;
            _index["settings"] = analysis;
        }
        ESIndex& append(const std::string& key,
            const std::string& type = "text",
            const std::string& analyzer = "ik_max_word",
            bool enabled = true) {
            Json::Value fields;
            fields["type"] = type;
            fields["analyzer"] = analyzer;
            if (enabled == false) fields["enabled"] = enabled;
            _properties[key] = fields;
            return *this;
        }
        bool create(const std::string& index_id = "default_index_id") {
            Json::Value mappings;
            mappings["dynamic"] = true;
            mappings["properties"] = _properties;
            _index["mappings"] = mappings;

            std::string body;
            bool ret = Serialize(_index, body);
            if (ret == false) {
                LOG_ERROR("索引序列化失败！");
                return false;
            }
            LOG_DEBUG("{}", body);
            //2. 发起搜索请求
            try {
                auto rsp = _client->index(_name, _type, index_id, body);
                if (rsp.status_code < 200 || rsp.status_code >= 300) {
                    LOG_ERROR("创建ES索引 {} 失败，响应状态码异常: {}", _name, rsp.status_code);
                    return false;
                }
            }
            catch (std::exception& e) {
                LOG_ERROR("创建ES索引 {} 失败: {}", _name, e.what());
                return false;
            }
            return true;
        }
    private:
        std::string _name;
        std::string _type;
        Json::Value _properties;
        Json::Value _index;
        std::shared_ptr<elasticlient::Client> _client;
    };

    class ESInsert {
    public:
        ESInsert(std::shared_ptr<elasticlient::Client>& client,
            const std::string& name,
            const std::string& type = "_doc") :
            _name(name), _type(type), _client(client) {
        }
        template<typename T>
        ESInsert& append(const std::string& key, const T& val) {
            _item[key] = val;
            return *this;
        }
        bool insert(const std::string id = "") {
            std::string body;
            bool ret = Serialize(_item, body);
            if (ret == false) {
                LOG_ERROR("索引序列化失败！");
                return false;
            }
            LOG_DEBUG("{}", body);
            //2. 发起搜索请求
            try {
                auto rsp = _client->index(_name, _type, id, body);
                if (rsp.status_code < 200 || rsp.status_code >= 300) {
                    LOG_ERROR("新增数据 {} 失败，响应状态码异常: {}", body, rsp.status_code);
                    return false;
                }
            }
            catch (std::exception& e) {
                LOG_ERROR("新增数据 {} 失败: {}", body, e.what());
                return false;
            }
            return true;
        }
    private:
        std::string _name;
        std::string _type;
        Json::Value _item;
        std::shared_ptr<elasticlient::Client> _client;
    };

    class ESRemove {
    public:
        ESRemove(std::shared_ptr<elasticlient::Client>& client,
            const std::string& name,
            const std::string& type = "_doc") :
            _name(name), _type(type), _client(client) {
        }
        bool remove(const std::string& id) {
            try {
                auto rsp = _client->remove(_name, _type, id);
                if (rsp.status_code < 200 || rsp.status_code >= 300) {
                    LOG_ERROR("删除数据 {} 失败，响应状态码异常: {}", id, rsp.status_code);
                    return false;
                }
            }
            catch (std::exception& e) {
                LOG_ERROR("删除数据 {} 失败: {}", id, e.what());
                return false;
            }
            return true;
        }
    private:
        std::string _name;
        std::string _type;
        std::shared_ptr<elasticlient::Client> _client;
    };

    class ESSearch {
    public:
        ESSearch(std::shared_ptr<elasticlient::Client>& client,
            const std::string& name,
            const std::string& type = "_doc") :
            _name(name), _type(type), _client(client) {
        }
        ESSearch& append_must_not_terms(const std::string& key, const std::vector<std::string>& vals) {
            Json::Value fields;
            for (const auto& val : vals) {
                fields[key].append(val);
            }
            Json::Value terms;
            terms["terms"] = fields;
            _must_not.append(terms);
            return *this;
        }
        ESSearch& append_should_match(const std::string& key, const std::string& val) {
            Json::Value field;
            field[key] = val;
            Json::Value match;
            match["match"] = field;
            _should.append(match);
            return *this;
        }
        ESSearch& append_must_term(const std::string& key, const std::string& val) {
            Json::Value field;
            field[key] = val;
            Json::Value term;
            term["term"] = field;
            _must.append(term);
            return *this;
        }
        ESSearch& append_must_match(const std::string& key, const std::string& val) {
            Json::Value field;
            field[key] = val;
            Json::Value match;
            match["match"] = field;
            _must.append(match);
            return *this;
        }
        Json::Value search() {
            Json::Value cond;
            if (_must_not.empty() == false) cond["must_not"] = _must_not;
            if (_should.empty() == false) cond["should"] = _should;
            if (_must.empty() == false) cond["must"] = _must;
            Json::Value query;
            query["bool"] = cond;
            Json::Value root;
            root["query"] = query;

            std::string body;
            bool ret = Serialize(root, body);
            if (ret == false) {
                LOG_ERROR("索引序列化失败！");
                return Json::Value();
            }
            LOG_DEBUG("{}", body);
            //2. 发起搜索请求
            cpr::Response rsp;
            try {
                rsp = _client->search(_name, _type, body);
                if (rsp.status_code < 200 || rsp.status_code >= 300) {
                    LOG_ERROR("检索数据 {} 失败，响应状态码异常: {}", body, rsp.status_code);
                    return Json::Value();
                }
            }
            catch (std::exception& e) {
                LOG_ERROR("检索数据 {} 失败: {}", body, e.what());
                return Json::Value();
            }
            //3. 需要对响应正文进行反序列化
            LOG_DEBUG("检索响应正文: [{}]", rsp.text);
            Json::Value json_res;
            ret = UnSerialize(rsp.text, json_res);
            if (ret == false) {
                LOG_ERROR("检索数据 {} 结果反序列化失败", rsp.text);
                return Json::Value();
            }
            return json_res["hits"]["hits"];
        }
    private:
        std::string _name;
        std::string _type;
        Json::Value _must_not;
        Json::Value _should;
        Json::Value _must;
        std::shared_ptr<elasticlient::Client> _client;
    };
}