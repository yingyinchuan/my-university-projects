#include <odb/database.hxx> 
#include <odb/mysql/database.hxx>

#include "student.hxx" 
#include "student-odb.hxx"

#include <gflags/gflags.h>

DEFINE_string(host, "127.0.0.1", "mysql服务器地址");
DEFINE_int32(port, 3306, "服务器的监听端口");
DEFINE_string(db, "TestDB", "默认数据库");
DEFINE_string(user, "root", "用户名");
DEFINE_string(pswd, "123456", "密码");
DEFINE_string(cset, "utf8", "客户端字符集");
DEFINE_int32(max_pool, 3, "连接池最大数量");

void insert(odb::mysql::database& db)
{
    try
    {
        // 获取事务操作对象，开始事务
        odb::mysql::transaction trans(db.begin());
        Classes c1("一年级一班");
        Classes c2("一年级二班");
        db.persist(c1);
        db.persist(c2);
        // 提交事务
        trans.commit();
    }
    catch (const std::exception& e)
    {

        std::cerr << e.what() << '\n';
    }
}

int main(int argc, char* argv[])
{
    google::ParseCommandLineFlags(&argc, &argv, true);

    // 构造连接池工程配置对象
    std::unique_ptr<odb::mysql::connection_pool_factory> cpf(
        new odb::mysql::connection_pool_factory(FLAGS_max_pool, 0)
    );
    // 构造数据库操作对象
    odb::mysql::database db(
        FLAGS_user,
        FLAGS_pswd,
        FLAGS_db,
        FLAGS_host,
        FLAGS_port,
        "",
        FLAGS_cset,
        0,
        std::move(cpf));

    insert(db);

    return 0;
}