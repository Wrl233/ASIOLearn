// #include <asio.hpp>
// #include <thread>
// #include <memory>
// #include <vector>
// #include <mutex>
// #include <queue>
// #include <string>
// #include <chrono>
// #include <iostream>
// #include <sstream>
//
// // 辅助函数：将 std::thread::id 转为字符串（标准库实现，无需 fmt）
// std::string thread_id_to_string(const std::thread::id& tid) {
//     std::stringstream ss;
//     ss << tid;
//     return ss.str();
// }
//
// // Redis 发送客户端（核心包含 Send 函数）
// class RedisClient : public std::enable_shared_from_this<RedisClient> {
// public:
//     // 构造函数：绑定 io_context（asio 事件循环）
//     RedisClient(asio::io_context& io_ctx)
//         : io_context_(io_ctx)
//         , is_running_(true) {
//         // 启动发送线程（模拟 Redis 发送循环）
//         send_thread_ = std::thread(&RedisClient::SendLoop, this);
//     }
//
//     // 析构函数：资源清理
//     ~RedisClient() {
//         is_running_ = false;
//         cv_.notify_one(); // 唤醒发送线程，避免阻塞
//         if (send_thread_.joinable()) {
//             send_thread_.join();
//         }
//     }
//
//     // 核心 Send 函数：多线程安全调用，值捕捉避免空悬引用
//     void Send(const std::string& line) {
//         std::string tid = thread_id_to_string(std::this_thread::get_id());
//         std::cout << "[调用线程 " << tid << "] 发起发送：" << line << std::endl;
//
//         auto self = shared_from_this();
//         // asio::post 提交任务到 io_context 线程
//         asio::post(io_context_, [self, this, line]() {
//             // 此处 line 是拷贝，生命周期与原参数无关
//             std::lock_guard<std::mutex> lck(queue_mtx_);
//             requests_.push(line);
//             std::string tid_io = thread_id_to_string(std::this_thread::get_id());
//             std::cout << "[IO 线程 " << tid_io << "] 任务入队：" << line
//                       << "（队列大小：" << requests_.size() << "）" << std::endl;
//             cv_.notify_one(); // 通知发送线程有新数据
//         });
//     }
//
// private:
//     asio::io_context& io_context_;       // asio 事件循环
//     std::queue<std::string> requests_;   // 发送队列
//     std::mutex queue_mtx_;               // 队列互斥锁（多线程入队需保护）
//     std::condition_variable cv_;         // 条件变量（唤醒发送线程）
//     bool is_running_;                    // 发送线程运行开关
//     std::thread send_thread_;            // 模拟 Redis 发送线程
//
//     // 发送循环：从队列取数据，模拟发送到 Redis
//     void SendLoop() {
//         std::string tid_send = thread_id_to_string(std::this_thread::get_id());
//         while (is_running_) {
//             std::unique_lock<std::mutex> lck(queue_mtx_);
//             // 等待队列非空或退出信号
//             cv_.wait(lck, [this]() { return !requests_.empty() || !is_running_; });
//
//             // 退出逻辑
//             if (!is_running_ && requests_.empty()) break;
//
//             // 取队列数据并发送
//             while (!requests_.empty()) {
//                 std::string msg = requests_.front();
//                 requests_.pop();
//                 lck.unlock(); // 解锁后执行发送（避免阻塞入队）
//
//                 // 模拟 Redis 发送延迟（100ms）
//                 std::this_thread::sleep_for(std::chrono::milliseconds(100));
//                 std::cout << "[发送线程 " << tid_send << "] 成功发送到 Redis：" << msg << std::endl;
//
//                 lck.lock(); // 重新加锁，继续取数据
//             }
//         }
//         std::cout << "[发送线程 " << tid_send << "] 退出" << std::endl;
//     }
// };
//
// // 辅助函数：生成测试消息（替代 fmt::format）
// std::string generate_test_msg(int thread_idx, int msg_idx) {
//     std::stringstream ss;
//     ss << "线程" << thread_idx << "_消息" << msg_idx << ": Hello Redis";
//     return ss.str();
// }
//
// // 测试用：多线程调用 Send 函数
// void TestMultiThreadSend(std::shared_ptr<RedisClient> redis_client) {
//     // 模拟 3 个线程同时发送数据
//     std::vector<std::thread> test_threads;
//     for (int i = 0; i < 3; ++i) {
//         test_threads.emplace_back([redis_client, thread_idx = i]() {
//             // 每个线程发送 5 条数据
//             for (int j = 0; j < 5; ++j) {
//                 std::string msg = generate_test_msg(thread_idx, j);
//                 redis_client->Send(msg);
//                 // 模拟发送间隔（50ms）
//                 std::this_thread::sleep_for(std::chrono::milliseconds(50));
//             }
//         });
//     }
//
//     // 等待所有测试线程结束
//     for (auto& t : test_threads) {
//         t.join();
//     }
// }
//
// int main() {
// #if _WIN32
//     // Windows 控制台 UTF-8 编码设置
//     setlocale(LC_ALL, ".utf-8");
//     SetConsoleOutputCP(CP_UTF8);
// #endif
//
//     // 1. 初始化 asio io_context（事件循环）
//     asio::io_context io_ctx;
//     // 工作守护：避免 io_context::run() 无任务时退出
//     auto work_guard = asio::make_work_guard(io_ctx);
//
//     // 2. 启动 io_context 线程（处理 asio::post 提交的任务）
//     std::thread io_thread([&io_ctx]() {
//         std::string tid = thread_id_to_string(std::this_thread::get_id());
//         std::cout << "[IO 线程 " << tid << "] 启动" << std::endl;
//         io_ctx.run(); // 阻塞直到所有任务完成 + work_guard 重置
//         std::cout << "[IO 线程 " << tid << "] 退出" << std::endl;
//     });
//
//     // 3. 创建 RedisClient 实例
//     auto redis_client = std::make_shared<RedisClient>(io_ctx);
//
//     // 4. 多线程测试发送
//     std::cout << "=== 开始多线程发送测试 ===" << std::endl;
//     TestMultiThreadSend(redis_client);
//
//     // 5. 等待所有发送任务完成（模拟业务延迟）
//     std::this_thread::sleep_for(std::chrono::seconds(2));
//
//     // 6. 清理资源
//     work_guard.reset(); // 允许 io_context 退出
//     if (io_thread.joinable()) {
//         io_thread.join();
//     }
//
//     std::cout << "=== 测试结束 ===" << std::endl;
//     return 0;
// }


#include <asio.hpp>
#include <iostream>

// asio::io_context io_context;
// asio::executor_work_guard<asio::io_context::executor_type> work_guard(io_context.get_executor());
#include <thread>       // 线程ID、休眠
#include <chrono>       // 时间戳
#include <random>       // 随机耗时

// 全局随机数生成器（避免多线程竞争，这里单线程事件循环，简单处理）
std::mt19937 rng(std::random_device{}());
std::uniform_int_distribution<> dist(100, 900); // 随机耗时：10~100毫秒

// 任务函数：接收任务ID，模拟耗时操作后打印信息
void task(int task_id) {
    // 1. 生成随机耗时（模拟真实场景中的IO/计算）
    int delay_ms = dist(rng);
    std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));

    // 2. 打印关键信息：任务ID + 执行线程ID + 耗时 + 完成时间戳
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
    std::cout << "task " << task_id
              << " | thread ID: " << std::this_thread::get_id()
              << " | delay_ms: " << delay_ms << "ms"<<"\n";
}
int main(int argc, char* argv[]) {
    asio::io_context io_context;
    asio::io_context::strand strand_(io_context);
    // 关键1：添加工作守护（避免 run() 因“无任务”提前退出）
    asio::executor_work_guard<asio::io_context::executor_type> work_guard(
        io_context.get_executor()
    );

    // 关键2：启动 3 个线程，共同执行 io_context 的事件循环（多线程并行）
    std::vector<std::thread> threads;
    const int thread_num = 3; // 线程数可调整（2个以上即可）
    for (int i = 0; i < thread_num; ++i) {
        threads.emplace_back([&]() {
            io_context.run(); // 每个线程都调用 run()，自动负载均衡任务
        });
    }

    // 3. 按顺序提交 10 个任务（入队顺序：0→1→2→...→9）
    std::cout << "task：0→1→2→...→9\n" << std::endl;
    for (int i = 0; i < 10; ++i) {
        // io_context.post(std::bind(task, i)); //无序
        strand_.post(std::bind(task, i));//有序
    }

    // 4. 等待所有任务执行完毕（简化处理：休眠足够长时间，实际用信号/计数器）
    std::this_thread::sleep_for(std::chrono::seconds(2));

    // 5. 停止事件循环，回收线程
    io_context.stop();
    for (auto& t : threads) {
        t.join();
    }

    return 0;
}
