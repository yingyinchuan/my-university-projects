#include <sw/redis++/redis.h>
#include <memory>

namespace bite_im {
    class RedisClientFactory {
    public:
        static std::shared_ptr<sw::redis::Redis> create(
            const std::string& ip,
            const int port,
            const int db,
            const bool keep_alive) {
            sw::redis::ConnectionOptions opts;
            opts.host = ip;
            opts.port = port;
            opts.db = db;
            opts.keep_alive = keep_alive;
            auto res = std::make_shared<sw::redis::Redis>(opts);
            return res;
        }
    };

    class Session {
    public:
        Session(const std::shared_ptr<sw::redis::Redis>& redis_client)
            : redis_client_(redis_client) {
        }
        void append(const std::string& ssid, const std::string& uid) {
            redis_client_->set(ssid, uid);
        }
        void remove(const std::string& ssid) {
            redis_client_->del(ssid);
        }
        sw::redis::OptionalString uid(const std::string& ssid) {
            return redis_client_->get(ssid);
        }
    private:
        std::shared_ptr<sw::redis::Redis> redis_client_;
    };

    class Status {
    public:
        Status(const std::shared_ptr<sw::redis::Redis>& redis_client)
            : redis_client_(redis_client) {
        }
        void append(const std::string& uid) {
            redis_client_->set(uid, "");
        }
        void remove(const std::string& uid) {
            redis_client_->del(uid);
        }
        bool exists(const std::string& uid) {
            auto ret = redis_client_->get(uid);
            if (ret) return true;
            return false;
        }
    private:
        std::shared_ptr<sw::redis::Redis> redis_client_;
    };

    class Codes {
    public:
        Codes(const std::shared_ptr<sw::redis::Redis>& redis_client)
            : redis_client_(redis_client) {
        }
        void append(const std::string& cid, const std::string& code,
            const std::chrono::milliseconds& t = std::chrono::milliseconds(300000)) {
            redis_client_->set(cid, code, t);
        }
        void remove(const std::string& cid) {
            redis_client_->del(cid);
        }
        sw::redis::OptionalString code(const std::string& cid) {
            return redis_client_->get(cid);
        }
    private:
        std::shared_ptr<sw::redis::Redis> redis_client_;
    };
}