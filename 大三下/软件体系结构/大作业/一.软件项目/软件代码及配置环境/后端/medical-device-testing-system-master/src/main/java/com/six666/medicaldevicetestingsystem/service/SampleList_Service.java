package com.six666.medicaldevicetestingsystem.service;

import com.six666.medicaldevicetestingsystem.entity.SampleList;

import java.util.List;


public interface SampleList_Service {
    List<SampleList> get_sample_by_project_id(int project_id);
    SampleList get_sample_by_id(int id);
    boolean add_sample(String number,String name,String type_name,String model,String source,int project_id);
    boolean delete_sample(int id);
}
