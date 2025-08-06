#pragma once

#include <vector>
#include <string> 
#include <memory>

#include <cstdlib>

#include <odb/transaction.hxx>
#include <odb/query.hxx>
#include <odb/result.hxx>
#include <odb/database.hxx> 
#include <odb/mysql/database.hxx>

#include "user.hxx"
#include "user-odb.hxx"
#include "logger.hpp"

namespace bite_im {
    class UserTable {
    public:
        UserTable(const std::shared_ptr<odb::core::database>& db)
            : db_(db) {
        }

        bool insert(const std::shared_ptr<User>& user) {
            try {
                odb::transaction trans(db_->begin());
                db_->persist(user);
                trans.commit();
            }
            catch (std::exception& e) {
                LOG_ERROR("新增用户失败 {}:{}", user->user_id(), e.what());
                return false;
            }
            return true;
        }

        bool update(const std::shared_ptr<User>& user) {
            try {
                odb::transaction trans(db_->begin());
                db_->update(user);
                trans.commit();
            }
            catch (std::exception& e) {
                LOG_ERROR("更新用户失败 {}:{}", user->user_id(), e.what());
                return false;
            }
            return true;
        }

        std::shared_ptr<User> select_by_nickname(const std::string& nickname) {
            std::shared_ptr<User> res;
            typedef odb::query<User> query;
            try {
                odb::transaction trans(db_->begin());
                res = db_->query_one<User>(query::nickname == nickname);
                trans.commit();
            }
            catch (std::exception& e) {
                LOG_ERROR("昵称查询用户失败 {}:{}", nickname, e.what());
                return nullptr;
            }
            return res;
        }

        std::shared_ptr<User> select_by_email(const std::string& email) {
            std::shared_ptr<User> res;
            typedef odb::query<User> query;
            try {
                odb::transaction trans(db_->begin());
                res = db_->query_one<User>(query::email == email);
                trans.commit();
            }
            catch (std::exception& e) {
                LOG_ERROR("邮箱查询用户失败 {}:{}", email, e.what());
                return nullptr;
            }
            return res;
        }

        std::shared_ptr<User> select_by_id(const std::string& user_id) {
            std::shared_ptr<User> res;
            typedef odb::query<User> query;
            try {
                odb::transaction trans(db_->begin());
                res = db_->query_one<User>(query::user_id == user_id);
                trans.commit();
            }
            catch (std::exception& e) {
                LOG_ERROR("ID查询用户失败 {}:{}", user_id, e.what());
                return nullptr;
            }
            return res;
        }

        std::vector<std::shared_ptr<User>> select_multi_users(
            const std::vector<std::string>& user_id_list)
        {
            if (user_id_list.empty()) return {};

            std::vector<std::shared_ptr<User>> res;
            try {
                odb::transaction trans(db_->begin());

                auto q = odb::query<User>::user_id.in_range(
                    user_id_list.begin(), user_id_list.end());

                odb::result<User> result = db_->query<User>(q);
                for (auto it = result.begin(); it != result.end(); ++it) {
                    res.push_back(it.load());
                }

                trans.commit();
            }
            catch (const std::exception& e) {
                LOG_ERROR("批量查询用户失败: {}", e.what());
            }
            return res;
        }

    private:
        std::shared_ptr<odb::core::database> db_;
    };
}