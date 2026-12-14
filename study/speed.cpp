#include "api.hpp"
#include <sys/resource.h>
extern "C" int infer(int,const double*,int,int,uint64_t,int,int32_t*,uint64_t*);
static long memory() {
    std::ifstream status("/proc/self/status");
    std::string field,line;
    while(status>>field){
        if(field=="VmHWM:"){long v;status>>v;return v;}
        std::getline(status,line);
    }
    return -1;
}
int main(int argc,char** argv){
    if(argc!=4)return 2;
    const int id=std::stoi(argv[1]),d=std::stoi(argv[2]),config=std::stoi(argv[3]);
    constexpr int n=20000;
    std::vector<double> x(n*d);
    if(!std::cin.read((char*)x.data(),n*d*sizeof(double)))return 3;
    std::vector<int32_t> states(n);
    std::vector<uint64_t> latency(n);
    const long base=memory();
    auto run=[&](int size,bool timed){
        auto start=Output::Clock::now();
        if(infer(id,x.data(),size,d,93857,config,states.data(),timed?latency.data():nullptr))std::exit(4);
        return std::chrono::duration<double>(Output::Clock::now()-start).count();
    };
    run(n/10,false);
    std::array<double,3> small{},large{};
    for(int i=0;i<3;i++){small[i]=run(n/10,false);large[i]=run(n,false);}
    std::sort(large.begin(),large.end());std::sort(small.begin(),small.end());
    run(n,true);
    auto peak=memory();
    long init=std::accumulate(latency.begin(),latency.begin()+64,0L);
    std::sort(latency.begin()+64,latency.end());
    std::cout<<std::setprecision(10)<<n/large[1]<<" "<<latency[64+(n-64)/2]<<" "
             <<latency[64+(n-64)*99/100]<<" "<<init<<" "<<peak<<" "<<peak-base
             <<" "<<large[1]/small[1]<<"\n";
}
