#include "api.hpp"
#include "scoring.hpp"
#include "latent.hpp"
#include "market.hpp"
#include "temporal.hpp"
#include "networks.hpp"
#include "clusters.hpp"
#include "detectors.hpp"

static void reference(int id,const Input& a,Output& out) {
    std::array<double,3> prob{.333,.333,.334},scale{.45,1.,2.2};
    std::vector<double> quantiles;
    std::array<double,1024> history;
    double sd=0,base=0;
    for(int t=0;t<a.n;++t) {
        const double x=a(t);
        if(id==241) {out.put(t,0);continue;}
        if(id==243) {
            if(t<64) {base+=x*x;out.put(t,-1);continue;}
            const double z=x/std::max(1e-12,std::sqrt(base/64));
            for(int j=0;j<3;++j) {
                double d=z/scale[j];
                prob[j]=std::log((.94*prob[j]+.02)/scale[j])-.5*d*d;
            }
            latent_filter::relative_weights(prob);
            latent_filter::norm(prob);
            out.put(t,int(std::max_element(prob.begin(),prob.end())-prob.begin()));
            continue;
        }
        if(t<19) {out.put(t,-1);continue;}
        if(t==19 || x!=a(t-20)){
            const auto stats=centered_moments<long double>(20,[&](int i){return a(t-19+i);});
            sd=std::sqrt(stats.second/20.);
        }
        int n=int(quantiles.size());
        int state=n<3?-1:(sd>quantiles[n/3])+(sd>quantiles[2*n/3]);
        double& slot=history[(t-19)%history.size()];
        if(quantiles.size()==history.size())
            quantiles.erase(std::lower_bound(quantiles.begin(),quantiles.end(),slot));
        slot=sd;
        quantiles.insert(std::lower_bound(quantiles.begin(),quantiles.end(),sd),sd);
        out.put(t,state);
    }
}

extern "C" const char* registry(){
    static const std::string text=[](){
        std::map<int,std::string> m;
        for(auto section:{latent_methods(),market_methods(),temporal_methods(),network_methods(),cluster_methods(),detector_methods()})
            m.merge(section);
        m[241]="The classifier emits state zero at every step.";
        m[242]="The classifier compares a rolling 20-observation standard deviation with two empirical tercile cutoffs calculated before adding the current reading.";
        m[243]="A forward filter uses zero-mean Gaussian emissions with standard deviations of 0.45, 1 and 2.2 times the initial root mean square and a 96% probability of staying in each state.";
        std::string result;
        for(const auto& [id,info]:m)result+=std::to_string(id)+"\t"+info+"\n";
        return result;
    }();
    return text.c_str();
}

extern "C" int infer(int id,const double* x,int n,int d,uint64_t seed,int config,int32_t* labels,uint64_t* times) {
    if(n<=64 || (d!=1 && d!=3) || config<0 || config>2)return -1;
    Input a{x,n,d,seed,config};
    Output out{labels,times,n};
    try {
        bool ok=true;
        if(id>=241 && id<=243)reference(id,a,out);
        else if(id<=52)ok=latent(id,a,out);
        else if(id<=70)ok=market(id,a,out);
        else if(id<=92)ok=temporal(id,a,out);
        else if(id<=110)ok=networks(id,a,out);
        else if(id<=168)ok=clusters(id,a,out);
        else ok=detect(id,a,out);
        return ok && out.count==n ? 0 : -2;
    } catch (const std::exception&) {return -3;}
}
