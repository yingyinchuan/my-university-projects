#pragma once
#include <string>
#include <cstddef> // std::size_t
#include <memory>
#include <boost/date_time/posix_time/posix_time.hpp>
#include <odb/nullable.hxx>
#include <odb/core.hxx>

namespace bite_im {
#pragma db object table("user") pointer(std::shared_ptr)
        class User {
        public:
                User() = default;
                User(const std::string& uid, const std::string& nickname, const std::string& password)
                        : _user_id(uid), _nickname(nickname), _password(password) {
                }
                User(const std::string& uid, const std::string& email)
                        : _user_id(uid), _nickname(uid), _email(email) {
                }

                std::string user_id() const { return _user_id; }

                odb::nullable<std::string> nickname() const { return _nickname; }
                void nickname(const std::string& val) { _nickname = val; }

                odb::nullable<std::string> description() const { return _description; }
                void description(const std::string& val) { _description = val; }

                odb::nullable<std::string> password() const { return _password; }
                void password(const std::string& val) { _password = val; }

                odb::nullable<std::string> email() const { return _email; }
                void email(const std::string& val) { _email = val; }

                odb::nullable<std::string> avatar() const { return _avatar_id; }
                void avatar(const std::string& val) { _avatar_id = val; }

        private:
                friend class odb::access;
#pragma db id auto
                unsigned long _id;
#pragma db type("varchar(64)") index unique
                std::string _user_id;
#pragma db type("varchar(64)") index unique
                odb::nullable<std::string> _nickname;
                odb::nullable<std::string> _description;
#pragma db type("varchar(64)") index unique
                odb::nullable<std::string> _password;
#pragma db type("varchar(64)") index unique
                odb::nullable<std::string> _email;
#pragma db type("varchar(64)") index unique
                odb::nullable<std::string> _avatar_id;
        };
}
