#include <bits/stdc++.h>
using namespace std;

#include "ntt.h"
#include "xsi_loader.h"

constexpr int      HALF_CLK  = 5000;     // time scale for 1ns/1ps
constexpr int LIM                = 20;
using sdata = s_xsi_vlog_logicval;

struct Sim{ 
    Xsi::Loader& xsi;
    
    //Get port by name 
    int port(const char* name){
        int id = xsi.get_port_number(name);
        if(id < 0) 
            throw runtime_error(string("Port not found: ") + name);
        return id;
    }
   
    /*
    sdata -> (aval,bval) = 32 bit values 
    bval bit    aval bit    state 
        0           0         0
        0           1         1
        1           0         Z
        1           1         X
    */
    void put(int port,uint32_t val){
        sdata d{val,0u};
        xsi.put_value(port,&d);
    }
    
    //32 bit max
    static constexpr uint32_t create_mask(int width){
        return (width >= 32) ? 0xFFFFFFFFu : ((1u << width) - 1u);
    }
    
    uint32_t get(int port,int width){
        sdata d{}; 
        xsi.get_value(port,&d);
        uint32_t mask = create_mask(width);
        uint32_t unknown = mask & d.bVal; 
        
        if(unknown != 0){
            uint32_t if_x = unknown & d.aVal; 
            uint32_t if_z = unknown & ~(d.aVal);
            cerr << "X/Z detected on port " << port
                      << " (X mask=0x" << std::hex << if_x
                      << ", Z mask=0x" << if_z << std::dec << ")\n";
            throw runtime_error(string("Unknown logic"));
        }
        return d.aVal & mask;
    }
    
    //Clock driven 
    void tick(int port_clk){
        put(port_clk,0);
        xsi.run(HALF_CLK);
        put(port_clk,1);
        xsi.run(HALF_CLK);
    }
    
    //For longer length
    static vector<sdata>pack(const vector<uint64_t>& v,int width){
        int bits = v.size() * width; 
        int words = (bits + 31)/32; 
        vector<sdata> buf(words, sdata{0u, 0u});

        for(int i = 0;i < (int)v.size();++i){
            for(int b = 0;b < width;++b){
                int bit = i*width + b; 
                int cur_word = bit / 32; 
                int cur_idx = bit % 32; 
                
                if((v[i] >> b) & 1) 
                    buf[cur_word].aVal |= (1u << cur_idx);
            }
        }
        return buf;
    }
    static vector<uint64_t> unpack(const vector<sdata>& buf, int n, int width){
        vector<uint64_t>v(n,0);
        for(int i = 0;i < n;++i){
            for(int b = 0;b < width;++b){
                int bit = i*width + b; 
                int cur_word = bit/32; 
                int cur_idx = bit % 32; 
                
                if((buf[cur_word].bVal >> cur_idx) & 1) 
                    throw runtime_error(string("Unknown logic"));

                if((buf[cur_word].aVal >> cur_idx) & 1) 
                    v[i] |= (1ull << b);
            }
        }
        return v;
    }    
    void put_bus(int port, const vector<uint64_t>& v, int width){
        vector<sdata> buf = pack(v, width);
        xsi.put_value(port, buf.data());
    }

    vector<uint64_t> get_bus(int port, int n, int width){
        int words = (n*width + 31)/32;
        vector<sdata> buf(words, sdata{0u, 0u});
        xsi.get_value(port, buf.data());
        return unpack(buf, n, width);
    }
};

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
