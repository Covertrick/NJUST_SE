package com.six666.medicaldevicetestingsystem.service;

import com.baomidou.mybatisplus.extension.service.IService;
import com.six666.medicaldevicetestingsystem.entity.TestOffiers;

import java.util.List;

public interface TestOffiers_Service extends IService<TestOffiers> {
    Boolean  insert_testoffiers(int testid,int accountid);
    List<Integer> get_my_compare_plan_id(int account_id);

    List<Integer> get_account_id_by_test_id(List<Integer> ongoingTestIdList);
}
