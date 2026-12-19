#pragma once
#include <bits/stdc++.h>
using namespace std;
#include "xsi_loader.h"

constexpr int      HALF_CLK  = 5000;     // time scale for 1ns/1ps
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