#pragma once
class baseWindow {
    public:
        baseWindow(){};
        virtual bool isTerminated(){return false;};
        virtual void update(){};
        virtual ~baseWindow(){};
};