#pragma once
#include "api.hpp"

namespace financial {
using Vec=std::array<double,24>;
using Mat=std::array<std::array<double,3>,3>;
constexpr double eps=1e-10;
inline double sq(double x){return x*x;}
inline Mat invert(Mat c){
    Mat m{};
    for(int k=0;k<3;++k)m[k][k]=1.;
    for(int k=0;k<3;++k){
        double r=1./std::max(eps,c[k][k]);
        for(int j=0;j<3;++j) {c[k][j]*=r;m[k][j]*=r;}
        for(int i=0;i<3;++i)if(i!=k){
            double f=c[i][k];
            for(int j=0;j<3;++j){c[i][j]-=f*c[k][j];m[i][j]-=f*m[k][j];}
        }
    }
    return m;
}
inline double dist(const Vec& a,const Vec& b,int n,bool manhattan=false) {
    double s=0;
    for(int k=0;k<n;++k)s+=manhattan?std::abs(a[k]-b[k]):sq(a[k]-b[k]);
    return s/n;
}
struct Centers {
    Vec c[3]{},scale{},mu{};
    int n=0;
    Vec normalize(Vec v)const{
        for(int j=0;j<n;++j)v[j]=std::clamp((v[j]-mu[j])*scale[j],-15.,15.);
        return v;
    }
    int near(const Vec& x,bool manhattan=false)const{
        int best=0;
        for(int i=1;i<3;++i)if(dist(x,c[i],n,manhattan)<dist(x,c[best],n,manhattan))best=i;
        return best;
    }
    void fit(std::vector<Vec>& train,int width,int id){
        n=width;
        int m=int(train.size());
        for(int j=0;j<n;++j){
            const auto [mean,scatter]=centered_moments<long double>(m,[&](int i){return train[i][j];});
            mu[j]=mean;
            scale[j]=(id==61||id==62||id==66||id==67)?1.:1./std::sqrt(std::max(1e-6,scatter/m));
        }
        for(auto& x:train)x=normalize(x);
        if(id==65||id==70||id==59||id==66||id==67){
            auto tmp=train;
            std::vector<int> w(m,1);
            while(m>3){
                double best=1e100;int l=0,r=1;
                for(int i=0;i<m;++i)for(int j=0;j<i;++j){
                    double d=dist(tmp[i],tmp[j],n,id==66||id==67)*w[i]*w[j]/(w[i]+w[j]);
                    if(d<best){best=d;l=j;r=i;}
                }
                for(int k=0;k<n;++k)tmp[l][k]=(tmp[l][k]*w[l]+tmp[r][k]*w[r])/(w[l]+w[r]);
                w[l]+=w[r];--m;tmp[r]=tmp[m];w[r]=w[m];
            }
            std::copy_n(tmp.begin(),3,c);return;
        }
        c[0]=train[m/2];
        for(int j=1;j<3;++j){
            double far=-1;
            for(const auto& x:train){
                double cost=dist(x,c[0],n);
                if(j==2)cost=std::min(cost,dist(x,c[1],n));
                if(cost>far){far=cost;c[j]=x;}
            }
        }
        for(int it=0;it<10;++it){
            Vec next[3]{};int w[3]{};
            for(auto& x:train){
                int z=near(x);w[z]++;
                for(int j=0;j<n;++j)next[z][j]+=x[j];
            }
            for(int z=0;z<3;++z)if(w[z])for(int j=0;j<n;++j)c[z][j]=next[z][j]/w[z];
        }
    }
};
struct Jump {
    double cost[6]{},w[3]{1./3,1./3,1./3};
    int old=-1;
    int step(int id,const Vec& x,Centers& bank,double penalty) {
        double loss[3]{};
        for(int j=0;j<3;++j)loss[j]=dist(x,bank.c[j],bank.n);
        if(id==56) {
            static const double grid[6][3]={{1,0,0},{0,1,0},{0,0,1},{.5,.5,0},{.5,0,.5},{0,.5,.5}};
            double next[6];
            for(int j=0;j<6;++j) {
                double best=1e100,dot=0;
                for(int l=0;l<3;++l)dot+=loss[l]*grid[j][l];
                for(int k=0;k<6;++k){
                    double delta=0;
                    for(int l=0;l<3;++l)delta+=std::abs(grid[j][l]-grid[k][l]);
                    best=std::min(best,cost[k]+.25*penalty*sq(delta));
                }
                next[j]=dot+best;
            }
            int z=int(std::min_element(next,next+6)-next);
            for(int j=0;j<6;++j)cost[j]=next[j]-next[z];
            return int(std::max_element(grid[z],grid[z]+3)-grid[z]);
        }
        if(id==57) {
            double total=0;
            for(int j=0;j<3;++j)total+=w[j]=1./(eps+loss[j]+penalty*sq(1-w[j]));
            for(double& v:w)v/=total;
            return int(std::max_element(w,w+3)-w);
        }
        double next[3];
        for(int j=0;j<3;++j){
            next[j]=loss[j]+(id==53?((old<0||j==old)?0:penalty):std::min(cost[j],penalty));
        }
        int z=int(std::min_element(next,next+3)-next);
        for(int j=0;j<3;++j)cost[j]=next[j]-next[z];
        old=z;
        return z;
    }
};
inline Vec descriptor(int id,const Input&a,int t,int width,const Vec& norm,int& n) {
    Vec f{},m{};
    Mat cov{};
    double path[3][32]{};
    int d=a.d;
    for(int k=0;k<width;++k)for(int j=0;j<d;++j){
        double v=std::clamp((a(t-width+1+k,j)-norm[j])*norm[j+3],-30.,30.);
        path[j][k]=v;m[j]+=v/width;
    }
    if(id<=57||id==58) {
        double v=0,neg=0,r=0,energy=0,prev=0;
        for(int k=0;k<width;++k){
            double u=path[0][k];
            v+=sq(u);neg+=sq(std::min(0.,u));r+=std::abs(u);
            energy+=prev*u;prev=u;
        }
        n=5;f[0]=std::log(v/width+.0001);f[1]=std::sqrt(neg/width);f[2]=m[0];
        f[3]=energy/(v+eps);f[4]=r/width;
        return f;
    }
    if(id==61||id==62) {
        static constexpr double dirs[4][3]={{1,0,0},{0,.7071,.7071},{.57735,.57735,.57735},{.7071,-.7071,0}};
        int count=id==61?1:4;
        for(int i=0;i<count;++i) {
            double q[32]{};
            for(int k=0;k<width;++k)for(int j=0;j<d;++j)q[k]+=dirs[i][j]*path[j][k];
            std::sort(q,q+width);
            for(int j=0;j<6;++j) f[6*i+j]=q[(2*j+1)*width/12];
        }
        n=6*count;return f;
    }
    if(id==63) {
        for(int k=0;k<width;++k) {
            double u=path[0][k];
            double dx[3]={1./width,u/std::sqrt(width),std::abs(u)/width};
            for(int i=0;i<3;++i)for(int j=0;j<3;++j)
                f[3+3*i+j]+=(f[i]+.5*dx[i])*dx[j];
            for(int i=0;i<3;++i)f[i]+=dx[i];
        }
        n=12;return f;
    }
    for(int i=0;i<3;++i)for(int j=0;j<3;++j) {
        if(id==60) {
            for(int freq=1;freq<=3;++freq){
                std::complex<double> left=0,right=0;
                auto step=std::polar(1.,6.283185307179586*freq/width);
                std::complex<double> u=1.;
                for(int k=0;k<width;++k){left+=path[i][k]*u;right+=path[j][k]*u;u*=step;}
                cov[i][j]+=std::real(left*std::conj(right));
            }
        } else for(int k=0;k<width;++k)cov[i][j]+=(path[i][k]-m[i])*(path[j][k]-m[j])/width;
    }
    if(id==67){
        std::array<double,3> u{},cu{};
        double ev=0.;
        for(int axis=0;axis<3;++axis){
            std::array<double,3> candidate{};
            candidate[axis]=1.;
            for(int it=0;it<6;++it){
                std::array<double,3> v{};
                for(int i=0;i<3;++i)for(int j=0;j<3;++j)v[i]+=cov[i][j]*candidate[j];
                const double size=std::sqrt(sq(v[0])+sq(v[1])+sq(v[2]));
                if(size==0.)break;
                for(int j=0;j<3;++j)candidate[j]=v[j]/size;
            }
            std::array<double,3> image{};
            double value=0.;
            for(int i=0;i<3;++i){
                for(int j=0;j<3;++j)image[i]+=cov[i][j]*candidate[j];
                value+=candidate[i]*image[i];
            }
            if(value>ev){ev=value;u=candidate;cu=image;}
        }
        for(int i=0;i<3;++i)for(int j=0;j<3;++j)
            cov[i][j]+=ev*u[i]*u[j]-cu[i]*u[j]-cu[j]*u[i];
    }
    for(int i=0;i<3;++i)cov[i][i]=std::max(0.,cov[i][i])+.002;
    if(id==70||id==68){
        auto inv=invert(cov);
        if(id==68){
            n=0;
            for(int i=0;i<3;++i)for(int j=i;j<3;++j){
                double v=inv[i][j];
                f[n++]=(i==j||std::abs(v)>.15*std::sqrt(inv[i][i]*inv[j][j]))?v:0;
            }
            for(int j=0;j<3;++j)f[n++]=m[j];
        } else {
            double aa=0,ab=0,bb=0;
            for(int i=0;i<3;++i)for(int j=0;j<3;++j){
                aa+=inv[i][j];ab+=inv[i][j]*m[i];bb+=inv[i][j]*m[i]*m[j];
            }
            double det=std::max(aa*bb-ab*ab,1e-5);
            n=3;f[0]=std::log1p(aa/det);f[1]=std::asinh(-2*ab/det);f[2]=std::log1p(bb/det);
        }
    } else if(id==69){
        n=2;double b[3]={.5,.5,.5};
        for(int i=0;i<3;++i)++b[(cov[i][i]>.5)+(cov[i][i]>1.5)];
        f[0]=std::log(b[0]/b[2]);f[1]=std::log(b[1]/b[2]);
    } else {
        n=0;
        for(int i=0;i<3;++i)for(int j=i;j<3;++j) {
            if(id==64||id==65)f[n++]=cov[i][j];
            else if(i!=j)f[n++]=cov[i][j]/std::sqrt(cov[i][i]*cov[j][j]);
        }
        if(id==59)for(int i=0;i<3;++i){f[n++]=m[i];f[n++]=std::sqrt(cov[i][i]);}
    }
    return f;
}

inline int fourier_partition(const Vec& links){
    double best=0;
    int label=0;
    for(int k=0;k<4;++k) {
        double r=k==3?(links[0]+links[1]+links[2])/3.:links[k];
        double n=k==3?3:2;
        r=std::clamp(r,0.,.9999);
        double value=-std::log(1+(n-1)*r)-(n-1)*std::log(1-r);
        if(value>best){best=value;label=k+1;}
    }
    return label;
}
}

inline bool market(int id,const Input& a,Output& out) {
    using namespace financial;
    if(id<53||id>70)return false;
    int width=std::array<int,3>{12,20,32}[a.config];
    Vec norm{},weights{};
    Centers bank;
    Jump jumps;
    int n=0,label=-1;
    double threshold=std::array<double,3>{1.,4.,12.}[a.config];
    std::vector<Vec> train;
    double scale=0,center=0,prior=.5;
    Vec prev{},coef[2]{};
    double probs[3]{1./3,1./3,1./3};
    for(int t=0;t<a.n;++t){
        if(t<64) {
            if(t==63) {
                for(int j=0;j<a.d;++j){
                    const auto [mean,scatter]=centered_moments<long double>(64,[&](int i){return a(i,j);});
                    norm[j]=mean;
                    norm[3+j]=1./std::sqrt(std::max(1e-18,scatter/64));
                }
                for(int i=width-1;i<=63;++i)train.push_back(descriptor(id,a,i,width,norm,n));
                bank.fit(train,n,id);
                if(id==55) {
                    double peak=eps;
                    for(int j=0;j<n;++j) {
                        double mean=(bank.c[0][j]+bank.c[1][j]+bank.c[2][j])/3;
                        for(auto& c:bank.c)weights[j]+=sq(c[j]-mean);
                        peak=std::max(peak,weights[j]);
                    }
                    for(int j=0;j<n;++j) {
                        weights[j]=std::sqrt(std::max(0.,weights[j]/peak-.2));
                        for(auto& c:bank.c)c[j]*=weights[j];
                    }
                }
                if(id==64) {
                    std::vector<double> levels;
                    for(auto& x:train)levels.push_back((x[0]+x[3]+x[5])/3);
                    std::sort(levels.begin(),levels.end());center=levels[levels.size()/2];
                    scale=4./(.1+levels[levels.size()*3/4]-levels[levels.size()/4]);
                }
            }
            out.put(t,-1);continue;
        }
        auto raw=descriptor(id,a,t,width,norm,n);
        auto x=bank.normalize(raw);
        if(id<=57) {
            if(id==55)for(int j=0;j<n;++j)x[j]*=weights[j];
            label=jumps.step(id,x,bank,threshold);
        } else if(id==60)label=fourier_partition(raw);
        else if(id==64) {
            double u=(x[0]+x[3]+x[5])/3;
            double p=1./(1.+std::exp(std::clamp(-scale*(u-center),-70.,70.)));
            double gradient=0;
            for(int j=0;j<n;++j) {
                double y0=coef[0][j]+coef[0][j+n]*prev[j], y1=coef[1][j]+coef[1][j+n]*prev[j];
                double residual=std::clamp(x[j]-(y0+prior*(y1-y0)),-5.,5.);
                for(int k=0;k<2;++k) {
                    const double step=.025*(k?prior:1-prior)*residual/(1.+sq(prev[j]));
                    coef[k][j]+=step;coef[k][j+n]+=step*prev[j];
                }
                gradient+=residual*(y1-y0);
            }
            center=std::clamp(center-.0005*prior*(1.-prior)*scale*gradient,-3.,3.);
            prev=x;prior=p;label=p>=.5;
        } else if(id==69){
            double total=0,stay=1.-1./(2.+threshold);
            double loss[3];
            for(int i=0;i<3;++i)loss[i]=dist(bank.c[i],x,n);
            const double best=*std::min_element(loss,loss+3);
            for(int i=0;i<3;++i) {
                probs[i]=(stay*probs[i]+(1-stay)/3.)*std::exp(best-loss[i]);
                total+=probs[i];
            }
            for(int i=0;i<3;++i) {
                probs[i]/=total;
                for(int j=0;j<n;++j)bank.c[i][j]+=.01*probs[i]*(x[j]-bank.c[i][j]);
            }
            label=int(std::max_element(probs,probs+3)-probs);
        } else if(id==58){
            if(t==64||t%width==0) {
                double old=0,current=0;
                for(int j=0;j<width;++j) {old+=sq(a(t-j-width)-norm[0]);current+=sq(a(t-j)-norm[0]);}
                if(t==64||std::abs(std::log((old+1e-18)/(current+1e-18)))>.5)
                    label=bank.near(x);
            }
        } else {
            label=bank.near(x,id==66||id==67);
            if(id==61||id==62||id==63)
                for(int j=0;j<n;++j)bank.c[label][j]+=.01*(x[j]-bank.c[label][j]);
        }
        out.put(t,label);
    }
    return true;
}

inline std::map<int,std::string> market_methods() {
    return {
        {53,"A greedy rule minimizes the current feature distance plus a fixed penalty for changing states."},
        {54,"Dynamic programming updates the minimum path cost for each endpoint using centers fitted during initialization."},
        {55,"An initial between-center separation score sets sparse feature weights before dynamic programming estimates the state path."},
        {56,"The implementation discretizes the probability simplex at six points and penalizes squared total variation between successive allocations."},
        {57,"A recursive fuzzy update combines inverse distances with penalties that depend on the previous membership vector."},
        {58,"The adaptation compares block sums of squared deviations on a logarithmic scale and selects among three volatility profiles."},
        {59,"The signature combines three pairwise correlations, three means and three standard deviations for hierarchical clustering."},
        {60,"The adaptation evaluates likelihood scores for partitions of three instruments using Fourier correlations at three frequencies."},
        {61,"Six empirical quantiles approximate squared Wasserstein distance, with incremental updates to the winning barycenter."},
        {62,"Four fixed projections with six quantiles each approximate sliced Wasserstein distance in a 24-dimensional representation."},
        {63,"A second-order path signature captures time, returns and absolute variation, with incremental updates to cluster centers."},
        {64,"A diagonal vector autoregression estimates two regimes recursively, with a logistic transition driven by the standardized covariance trace."},
        {65,"Ward clustering groups six distinct entries of the covariance matrix for each completed historical window."},
        {66,"Hierarchical clustering uses absolute distances between correlation profiles and weighted averages to update the centers during initialization."},
        {67,"Power iteration starts from each coordinate axis and selects the leading direction for projection before clustering residual correlations."},
        {68,"The ICC adaptation combines means with thresholded entries of a regularized inverse covariance matrix for three instruments."},
        {69,"A Gaussian mixture with Markov filtering operates on two log ratios of smoothed variance-category counts."},
        {70,"Hierarchical clustering compares three transformed efficient frontier coefficients from completed windows."}
    };
}
