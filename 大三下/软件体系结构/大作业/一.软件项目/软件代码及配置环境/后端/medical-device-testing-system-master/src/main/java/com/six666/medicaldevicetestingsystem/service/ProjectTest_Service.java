package com.six666.medicaldevicetestingsystem.service;

import com.baomidou.mybatisplus.extension.service.IService;
import com.six666.medicaldevicetestingsystem.entity.Pair;
import com.six666.medicaldevicetestingsystem.entity.ProjectTest;

import java.util.Date;
import java.util.List;

public interface ProjectTest_Service extends IService<ProjectTest> {
    Boolean create_compare_plan(ProjectTest projectTest,int accountid);
    List<ProjectTest> get_my_test(List<Integer> test_id);

    Pair<List<Integer>,Date> get_project_test_id(Integer project_id);

    boolean finish_by_project_id(int projectId);

    boolean finish_by_test_id(int testId);

    List<ProjectTest> get_all_test();
}
