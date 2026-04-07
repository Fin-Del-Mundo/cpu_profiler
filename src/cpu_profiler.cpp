#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <thread>
#include <chrono>
#include <map>
#include <numeric>
#include <algorithm>
#include <filesystem>
#include <set>
#include <iomanip>
#include "matplotlibcpp.h"

namespace plt = matplotlibcpp;
namespace fs = std::filesystem;

// 获取系统当前所有的逻辑核心编号
std::vector<int> get_all_available_cores() {
    std::vector<int> cores;
    std::ifstream file("/proc/stat");
    std::string line;
    while (std::getline(file, line)) {
        if (line.compare(0, 3, "cpu") == 0 && line.size() > 3 && isdigit(line[3])) {
            std::istringstream ss(line);
            std::string cpu_label;
            ss >> cpu_label;
            cores.push_back(std::stoi(cpu_label.substr(3)));
        }
    }
    return cores;
}

// 用于存储CPU时间滴答的结构体
struct CpuData {
    unsigned long long user, nice, system, idle, iowait, irq, softirq, steal;
    unsigned long long get_total() const { return user + nice + system + idle + iowait + irq + softirq + steal; }
    unsigned long long get_idle() const { return idle + iowait; }
};

struct CoreStats {
    double min_usage = 100.0;
    double max_usage = 0.0;
    double avg_usage = 0.0;
    std::vector<double> history;
};

// 用于暂存线程信息以便排序的结构体
struct ThreadData {
    std::string tid;
    std::string name;
    unsigned long long ticks;
};

class CpuProfiler {
private:
    std::vector<int> target_cores;
    std::map<int, CpuData> prev_cpu_data;
    std::map<int, CoreStats> stats;

    std::map<int, CpuData> read_proc_stat() {
        std::ifstream file("/proc/stat");
        std::string line;
        std::map<int, CpuData> current_data;

        while (std::getline(file, line)) {
            if (line.compare(0, 3, "cpu") == 0 && line.size() > 3 && isdigit(line[3])) {
                std::istringstream ss(line);
                std::string cpu_label;
                CpuData data = {0};
                ss >> cpu_label >> data.user >> data.nice >> data.system >> data.idle 
                   >> data.iowait >> data.irq >> data.softirq >> data.steal;
                
                int core_id = std::stoi(cpu_label.substr(3));
                current_data[core_id] = data;
            }
        }
        return current_data;
    }

    // 扫描 /proc 获取在特定核心上高负载的线程，并按占用率排序
    void analyze_threads_on_core(int core_id, std::ofstream& report_file) {
        std::string header = "--- 核心 " + std::to_string(core_id) + " 上的活跃线程快照 ---\n";
        std::cout << header;
        report_file << "\n" << header;
        
        report_file << std::left << std::setw(10) << "TID" 
                    << " | " << std::setw(25) << "线程名称" 
                    << " | " << "CPU时间滴答 (累计)\n";
        report_file << std::string(60, '-') << "\n";

        // 创建一个 vector 用于暂存当前核心上的所有活跃线程
        std::vector<ThreadData> active_threads;

        for (const auto& entry : fs::directory_iterator("/proc")) {
            if (!entry.is_directory()) continue;
            std::string pid_str = entry.path().filename().string();
            if (!isdigit(pid_str[0])) continue;

            std::string task_path = entry.path().string() + "/task";
            if (!fs::exists(task_path)) continue;

            for (const auto& task_entry : fs::directory_iterator(task_path)) {
                std::string stat_file = task_entry.path().string() + "/stat";
                std::ifstream stat_stream(stat_file);
                if (!stat_stream.is_open()) continue;

                std::string line;
                std::getline(stat_stream, line);
                
                size_t rparen = line.find_last_of(')');
                if (rparen == std::string::npos) continue;
                
                std::string thread_name = line.substr(line.find_first_of('(') + 1, rparen - line.find_first_of('(') - 1);
                std::istringstream ss(line.substr(rparen + 2));
                std::string token;
                std::vector<std::string> fields;
                while (ss >> token) fields.push_back(token);

                if (fields.size() >= 37) {
                    int executing_core = std::stoi(fields[36]);
                    if (executing_core == core_id) {
                        unsigned long long utime = std::stoull(fields[11]);
                        unsigned long long stime = std::stoull(fields[12]);
                        if (utime + stime > 0) {
                            // [修改点 2]：将数据存入 vector 而不是直接打印
                            active_threads.push_back({
                                task_entry.path().filename().string(),
                                thread_name,
                                utime + stime
                            });
                        }
                    }
                }
            }
        }

        // 使用 std::sort 配合 Lambda 表达式，按 ticks 降序排列
        std::sort(active_threads.begin(), active_threads.end(), 
            [](const ThreadData& a, const ThreadData& b) {
                return a.ticks > b.ticks; // 降序：让滴答数最大的排在最前面
            }
        );

        // 遍历排序后的 vector 进行统一输出
        for (const auto& td : active_threads) {
            report_file << std::left << std::setw(10) << td.tid 
                        << " | " << std::setw(25) << td.name 
                        << " | " << td.ticks << "\n";
                        
            std::cout << "TID: " << td.tid 
                      << " | 名称: " << td.name 
                      << " | CPU时间滴答: " << td.ticks << std::endl;
        }
        
        if (active_threads.empty()) {
            std::cout << "(该核心当前无活跃的用户态/内核态任务快照)" << std::endl;
            report_file << "(该核心当前无活跃任务)\n";
        }
    }

public:
    CpuProfiler(std::vector<int> cores) : target_cores(cores) {
        prev_cpu_data = read_proc_stat();
        plt::backend("Agg"); 
    }

    void sample(int duration_seconds) {
        for (int i = 0; i < duration_seconds; ++i) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            auto current_data = read_proc_stat();

            for (int core : target_cores) {
                if (prev_cpu_data.count(core) == 0 || current_data.count(core) == 0) {
                    continue; 
                }

                auto prev = prev_cpu_data[core];
                auto curr = current_data[core];

                unsigned long long prev_total = prev.get_total();
                unsigned long long curr_total = curr.get_total();
                unsigned long long prev_idle = prev.get_idle();
                unsigned long long curr_idle = curr.get_idle();

                double totald = curr_total - prev_total;
                double idled = curr_idle - prev_idle;
                
                double usage = 0.0;
                if (totald > 0) {
                    usage = (totald - idled) / totald * 100.0;
                }

                stats[core].history.push_back(usage);
                stats[core].min_usage = std::min(stats[core].min_usage, usage);
                stats[core].max_usage = std::max(stats[core].max_usage, usage);
            }
            
            std::cout << "\r已采样: " << (i + 1) << " / " << duration_seconds << " 秒" << std::flush;
            prev_cpu_data = current_data;
        }
        std::cout << std::endl;
    }

    void generate_reports() {
        std::ofstream csv_file("cpu_report.csv");
        csv_file << "Core,Min(%),Max(%),Avg(%)" << "\n";

        std::ofstream thread_report_file("threads_analysis.txt");
        thread_report_file << "=========================================\n";
        thread_report_file << "         CPU 核心线程占用分析报告\n";
        thread_report_file << "         (已按历史累计占用时间降序排列)\n";
        thread_report_file << "=========================================\n";

        for (int core : target_cores) {
            auto& core_stats = stats[core];
            if (core_stats.history.empty()) continue;

            double sum = std::accumulate(core_stats.history.begin(), core_stats.history.end(), 0.0);
            core_stats.avg_usage = sum / core_stats.history.size();

            csv_file << core << "," << core_stats.min_usage << "," << core_stats.max_usage << "," << core_stats.avg_usage << "\n";
            
            std::cout << "\n[核心 " << core << " 统计] "
                      << "最低: " << core_stats.min_usage << "% "
                      << "最高: " << core_stats.max_usage << "% "
                      << "平均: " << core_stats.avg_usage << "%" << std::endl;

            plt::plot(core_stats.history, {{"label", "Core " + std::to_string(core)}});
            
            analyze_threads_on_core(core, thread_report_file);
        }
        
        csv_file.close();
        thread_report_file.close();

        plt::title("CPU Core Usage Over Time");
        plt::xlabel("Time (seconds)");
        plt::ylabel("Usage (%)");
        
        if (target_cores.size() <= 16) {
            plt::legend();
        }
        
        plt::save("cpu_usage.png");
        std::cout << "\n✅ 已生成报告: cpu_report.csv, cpu_usage.png 以及 threads_analysis.txt" << std::endl;
    }

    void trace_code_level(int core_id, int duration) {
        std::cout << "--> 正在生成核心 " << core_id << " 的代码热点报告..." << std::flush;
        std::stringstream cmd;
        cmd << "perf record -e cpu-clock -C " << core_id << " -g -- sleep " << duration << " >/dev/null 2>&1";
        system(cmd.str().c_str());
        
        // 导出带有 Overhead 百分比的函数开销汇总表
        std::string summary_name = "perf_summary_core_" + std::to_string(core_id) + ".txt";
        std::stringstream summary_cmd;
        summary_cmd << "perf report --stdio > " << summary_name << " 2>/dev/null";
        system(summary_cmd.str().c_str());
        std::cout << "\n    📊 汇总报表已生成: " << summary_name << std::flush;

        std::string report_name = "perf_report_core_" + std::to_string(core_id) + ".txt";
        std::stringstream report_cmd;
        report_cmd << "perf script > " << report_name << " 2>/dev/null";
        system(report_cmd.str().c_str());
        std::cout << " (已保存至 " << report_name << ")" << std::endl;
    }
};

void print_usage(const char* prog_name) {
    std::cout << "用法: " << prog_name << " [--duration=<秒数>] [--cores=<核心列表>]" << std::endl;
    std::cout << "示例:" << std::endl;
    std::cout << "  " << prog_name << "                         (默认分析所有核心，运行60秒)" << std::endl;
    std::cout << "  " << prog_name << " --cores=1-11,15          (分析核心1至11，以及核心15)" << std::endl;
    std::cout << "  " << prog_name << " --duration=30 --cores=0-3 (分析核心0至3，运行30秒)" << std::endl;
}

int main(int argc, char* argv[]) {
    int sample_duration = 60; 
    std::set<int> core_set;   
    bool cores_specified = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            print_usage(argv[0]);
            return 0;
        } 
        else if (arg.find("--duration=") == 0) {
            std::string val_str = arg.substr(11);
            try {
                sample_duration = std::stoi(val_str);
                if (sample_duration <= 0) {
                    std::cerr << "❌ 采样时间必须大于 0 秒。" << std::endl;
                    return 1;
                }
            } catch (...) {
                std::cerr << "❌ 无效的采样时间: " << val_str << std::endl;
                return 1;
            }
        } 
        else if (arg.find("--cores=") == 0) {
            cores_specified = true;
            std::string val_str = arg.substr(8);
            std::stringstream ss(val_str);
            std::string token;
            
            while (std::getline(ss, token, ',')) {
                size_t dash_pos = token.find('-');
                if (dash_pos != std::string::npos) {
                    try {
                        int start = std::stoi(token.substr(0, dash_pos));
                        int end = std::stoi(token.substr(dash_pos + 1));
                        if (start > end) std::swap(start, end); 
                        for (int c = start; c <= end; ++c) {
                            core_set.insert(c);
                        }
                    } catch (...) {
                        std::cerr << "❌ 无效的核心范围: " << token << std::endl;
                        return 1;
                    }
                } else {
                    try {
                        core_set.insert(std::stoi(token));
                    } catch (...) {
                        std::cerr << "❌ 无效的核心编号: " << token << std::endl;
                        return 1;
                    }
                }
            }
        } 
        else {
            std::cerr << "⚠️ 未知参数被忽略: " << arg << std::endl;
        }
    }

    std::vector<int> cores_to_monitor;
    
    if (!cores_specified) {
        std::cout << "💡 未指定 --cores 参数。默认分析所有可用 CPU 核心。" << std::endl;
        cores_to_monitor = get_all_available_cores();
    } else {
        cores_to_monitor.assign(core_set.begin(), core_set.end());
    }

    std::cout << "\n🚀 准备监控的核心: ";
    for (size_t i = 0; i < cores_to_monitor.size(); ++i) {
        std::cout << cores_to_monitor[i] << (i < cores_to_monitor.size() - 1 ? ", " : "");
    }
    std::cout << "\n⏱️  采样时长: " << sample_duration << " 秒" << std::endl;
    std::cout << "====================================" << std::endl;
    
    CpuProfiler profiler(cores_to_monitor);
    
    std::cout << "开始采样 CPU 数据..." << std::endl;
    profiler.sample(sample_duration);
    
    profiler.generate_reports();

    std::cout << "\n====================================" << std::endl;
    std::cout << "开始生成代码层级报告 (每个核心抓取5秒)..." << std::endl;
    int estimated_time = cores_to_monitor.size() * 5;
    std::cout << "⏳ 预计需耗时 " << estimated_time << " 秒，请耐心等待。" << std::endl;
    
    for (int core : cores_to_monitor) {
        profiler.trace_code_level(core, 5);
    }

    std::cout << "\n✅ 所有分析任务执行完毕！" << std::endl;
    return 0;
}