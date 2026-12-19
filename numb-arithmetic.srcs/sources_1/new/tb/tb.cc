#include <bits/stdc++.h>
using namespace std;

#include "ntt.h"
#include "sim.hpp"
#include "xsi_loader.h"

constexpr int LIM = 20;
using sdata = s_xsi_vlog_logicval;

std::mt19937 rng(42);
std::uniform_int_distribution<int64_t> dist(0, 65536);

int main(int argc, char** argv){
    if(argc < 3){
        cerr << "usage: " << argv[0] << " N path/to/xsimk.so" << endl;
        return 1;
    }
    int N = atoi(argv[1]);
    int tot_errors = 0;
    try{
        Xsi::Loader loader(argv[2], "libxv_simulator_kernel.so");
        s_xsi_setup_info info;
        memset(&info, 0, sizeof(info));
        loader.open(&info);

        Sim sim_tb{loader};
    
        //Get port
        int clk_port = sim_tb.port("i_clk");
        int rst_port = sim_tb.port("i_rst");
        int ivalid_port = sim_tb.port("i_valid");
        int x_port = sim_tb.port("x");
        int f_port = sim_tb.port("f");
        int ovalid_port = sim_tb.port("o_valid");
    
        //Reset test    
        sim_tb.put(ivalid_port,0); 
        sim_tb.put(rst_port,1);
        for(int i = 0;i < 5;++i) sim_tb.tick(clk_port);
        sim_tb.put(rst_port,0);
        if(sim_tb.get(ovalid_port,1) != 0){
            cout<<"cooked"<<endl;
            tot_errors++;
        }
        cout<<(sim_tb.get(ovalid_port,1) == 0 ? "reset worked" : "cooked")<<endl; 

        //Testing 
        for(int t = 0;t < 100;++t){
            int errors = 0;
            vector<uint64_t>xv(N);
            for(auto &v : xv) v = (uint64_t)dist(rng);

            sim_tb.put_bus(x_port,xv,17);
            sim_tb.put(ivalid_port,1);
            sim_tb.tick(clk_port);
            sim_tb.put(ivalid_port, 0);
        
            int cnt = 1; 
            while(sim_tb.get(ovalid_port,1) == 0 && cnt < LIM){
                sim_tb.tick(clk_port);
                ++cnt; 
            }
            int LG_N =  __builtin_ctz(N);
            if(cnt != LG_N + 1){
                cout<<"latency mismatched"<<endl;
                tot_errors++;
                break;
            }

            vector<uint64_t>res = sim_tb.get_bus(f_port,N,17);
            vector<int64_t>ref = ntt(vector<int64_t>(xv.begin(),xv.end()),false);
        
            for(int i = 0;i < N;++i){
                if(res[i] != (uint64_t)ref[i]){ 
                    ++errors;
                    cout << "MISMATCH: " << i << ": hw = " << res[i] << "  ref = " << ref[i] << endl;
                }
            }
            if(errors > 0) cout<<errors<<endl;
            tot_errors += errors;
        }
        cout<<"# errors: "<<tot_errors<<endl;       
    }  catch(exception& e){
        cerr << "error: " << e.what() << endl;
        return 1;
    }
    return (tot_errors > 0);
}
