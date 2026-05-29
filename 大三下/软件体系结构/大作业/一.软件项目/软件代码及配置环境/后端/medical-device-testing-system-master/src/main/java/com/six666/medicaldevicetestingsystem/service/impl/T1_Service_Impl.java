package com.six666.medicaldevicetestingsystem.service.impl;

import com.baomidou.mybatisplus.core.conditions.query.QueryWrapper;
import com.baomidou.mybatisplus.extension.service.impl.ServiceImpl;
import com.six666.medicaldevicetestingsystem.entity.T1;
import com.six666.medicaldevicetestingsystem.mapper.T1_Mapper;
import com.six666.medicaldevicetestingsystem.service.T1_Service;
import org.springframework.stereotype.Service;

import java.util.List;

@Service
public class T1_Service_Impl extends ServiceImpl<T1_Mapper,T1> implements T1_Service {
    @Override
    public List<T1> list_k(int k) {
        QueryWrapper<T1> queryWrapper=new QueryWrapper<>();
        queryWrapper.eq("k",k);
        return list(queryWrapper);
    }
}
