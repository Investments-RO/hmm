#pragma once
#include <bits/stdc++.h>

template<class Real=double,class Read>
inline std::pair<double,double> centered_moments(int n,Read value) {
    const Real origin=value(0);
    Real sum=0;
    for(int i=1;i<n;++i)sum+=Real(value(i))-origin;
    const Real shift=sum/n;
    Real scatter=0;
    for(int i=0;i<n;++i){
        const Real d=(Real(value(i))-origin)-shift;
        scatter+=d*d;
    }
    return {double(origin+shift),double(scatter)};
}

struct Input {
    const double* x;
    int n,d;
    uint64_t seed;
    int config;
    double operator()(int i,int j=0) const {return x[size_t(i)*d+j];}
};

struct Output {
    int32_t* labels;
    uint64_t* times;
    int n;
    int count=0;
    using Clock=std::chrono::steady_clock;
    Clock::time_point last=Clock::now();

    void put(int t,int label) {
        if(t!=count || t>=n || label< -1) throw std::logic_error("Invalid response");
        labels[count++]=label;
        if(times) {
            auto now=Clock::now();
            times[t]=std::chrono::duration_cast<std::chrono::nanoseconds>(now-last).count();
            last=now;
        }
    }
};
