#pragma once

#include <elasticlient/client.h>
#include <json/json.h>
#include <cpr/cpr.h>
#include <memory>
#include <string>
#include <vector>
#include "logger.hpp"

// 序列化 JSON 对象到字符串
static bool serialize(const Json::Value& root, std::string& output) {
    try {
        Json::StreamWriterBuilder builder;
        builder["indentation"] = "  ";
        output = Json::writeString(builder, root);
        return true;
    }
    catch (...) {
        return false;
    }
}

// 从字符串反序列化 JSON 对象
static bool deserialize(const std::string& input, Json::Value& root) {
    Json::CharReaderBuilder builder;
    const std::unique_ptr<Json::CharReader> reader(builder.newCharReader());

    const char* start = input.c_str();
    const char* end = start + input.length();
    return reader->parse(start, end, &root, nullptr);
}


class EsIndex {
public:
    EsIndex(std::shared_ptr<elasticlient::Client> client, std::string name)
        : idx_name_(name), client_(client)
    {
        settings_["analysis"]["analyzer"]["ik"]["tokenizer"] = "ik_max_word";
        mappings_["dynamic"] = true;
    }

    EsIndex& append(
        const std::string& fields_name,
        const std::string& type = "text",
        const std::string& analyzer = "ik_max_word",
        bool enabled = true)
    {
        Json::Value fields;
        fields["type"] = type;
        fields["analyzer"] = analyzer;
        if (enabled == false)
            fields["enabled"] = false;
        mappings_["properties"][fields_name] = fields;

        return *this;
    }

    bool create(const std::string& idx_id = "default_index_id")
    {
        if (!client_) {
            LOG_ERROR("Elasticsearch 客户端未初始化");
            return false;
        }

        Json::Value index;
        index["settings"] = settings_;
        index["mappings"] = mappings_;

        std::string body;
        if (!serialize(index, body)) {
            LOG_ERROR("索引结构序列化失败");
            return false;
        }

        try {
            auto rsp = client_->index(idx_name_, "", idx_id, body.c_str());
            if (rsp.status_code < 200 || rsp.status_code >= 300) {
                LOG_ERROR("创建索引 {} 失败，状态码: {}", idx_name_, rsp.status_code);
                return false;
            }
        }
        catch (const std::exception& e) {
            LOG_ERROR("创建索引 {} 异常: {}", idx_name_, e.what());
            return false;
        }

        LOG_DEBUG("创建索引 {} 成功", idx_name_);
        return true;
    }

private:
    std::string idx_name_;
    Json::Value settings_;
    Json::Value mappings_;
    std::shared_ptr<elasticlient::Client> client_;
};


class EsInsert {
public:
    EsInsert(std::shared_ptr<elasticlient::Client> client, std::string name)
        : idx_name_(name), client_(client) {

    }

    template<typename T>
    EsInsert& append(const std::string& key, const T& val)
    {
        item_[key] = val;
        return *this;
    }

    bool insert(const std::string& idx_id = "")
    {
        if (!client_) {
            LOG_ERROR("Elasticsearch 客户端未初始化");
            return false;
        }

        std::string body;
        if (!serialize(item_, body)) {
            LOG_ERROR("索引结构序列化失败");
            return false;
        }

        try {
            auto rsp = client_->index(idx_name_, "", idx_id, body.c_str());
            if (rsp.status_code < 200 || rsp.status_code >= 300) {
                LOG_ERROR("新增数据 {} 失败，状态码: {}", body, rsp.status_code);
                return false;
            }
        }
        catch (const std::exception& e) {
            LOG_ERROR("新增数据 {} 异常: {}", body, e.what());
            return false;
        }

        LOG_DEBUG("新增数据成功");
        return true;
    }

private:
    std::string idx_name_;
    Json::Value item_;
    std::shared_ptr<elasticlient::Client> client_;

};

class EsRemove {
public:
    EsRemove(
        std::shared_ptr<elasticlient::Client>& client, const std::string& name)
        :idx_name_(name), client_(client) {

    }

    bool remove(const std::string& id) {
        try {
            auto rsp = client_->remove(idx_name_, "", id);
            if (rsp.status_code < 200 || rsp.status_code >= 300) {
                LOG_ERROR("删除数据 {} 失败，响应状态码异常: {}", id, rsp.status_code);
                return false;
            }
        }
        catch (std::exception& e) {
            LOG_ERROR("删除数据 {} 失败: {}", id, e.what());
            return false;
        }

        LOG_DEBUG("删除数据成功");
        return true;
    }
private:
    std::string idx_name_;
    std::shared_ptr<elasticlient::Client> client_;
};

class EsSearch {
public:
    EsSearch(
        std::shared_ptr<elasticlient::Client>& client, const std::string& name)
        :idx_name_(name), client_(client) {

    }

    EsSearch& append_must_not_terms(const std::string& key, const std::vector<std::string>& vals)
    {
        Json::Value fields;
        for (auto& val : vals) {
            fields[key].append(val);
        }

        Json::Value terms;
        terms["terms"] = fields;
        must_not_.append(terms);

        return *this;
    }

    EsSearch& append_must_term(const std::string& key, const std::string& val)
    {
        Json::Value field;
        field[key] = val;
        Json::Value term;
        term["term"] = field;
        must_.append(term);

        return *this;
    }

    EsSearch& append_must_match(const std::string& key, const std::string& val)
    {
        Json::Value field;
        field[key] = val;
        Json::Value match;
        match["match"] = field;
        must_.append(match);

        return *this;
    }

    EsSearch& append_should_match(const std::string& key, const std::string& val)
    {
        Json::Value field;
        field[key] = val;
        Json::Value match;
        match["match"] = field;
        should_.append(match);

        return *this;
    }

    Json::Value search()
    {
        Json::Value cond;
        if (!must_not_.empty())
            cond["must_not"] = must_not_;
        if (!must_.empty())
            cond["must"] = must_;
        if (!should_.empty())
            cond["should"] = should_;

        Json::Value query;
        query["bool"] = cond;
        Json::Value root;
        root["query"] = query;

        std::string body;
        if (!serialize(root, body)) {
            LOG_ERROR("索引结构序列化失败");
            return Json::Value();
        }

        cpr::Response rsp;
        try {
            rsp = client_->search(idx_name_, "", body.c_str());
            if (rsp.status_code < 200 || rsp.status_code >= 300) {
                LOG_ERROR("检索数据 {} 失败，状态码: {}", body, rsp.status_code);
                return Json::Value();
            }
        }
        catch (const std::exception& e) {
            LOG_ERROR("检索数据 {} 异常: {}", body, e.what());
            return Json::Value();
        }

        LOG_DEBUG("检索响应正文: [{}]", rsp.text);

        Json::Value result;
        bool ret = deserialize(rsp.text, result);

        if (ret == false) {
            LOG_ERROR("检索数据 {} 结果反序列化失败", rsp.text);
            return Json::Value();
        }
        return result["hits"]["hits"];
    }

private:
    std::string idx_name_;
    Json::Value must_not_;
    Json::Value must_;
    Json::Value should_;
    std::shared_ptr<elasticlient::Client> client_;
};