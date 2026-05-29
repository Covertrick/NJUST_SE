package com.six666.medicaldevicetestingsystem.service;

import com.baomidou.mybatisplus.extension.service.IService;
import com.six666.medicaldevicetestingsystem.entity.T1;

import java.util.List;

public interface T1_Service extends IService<T1> {
    public List<T1> list_k(int k);
}
