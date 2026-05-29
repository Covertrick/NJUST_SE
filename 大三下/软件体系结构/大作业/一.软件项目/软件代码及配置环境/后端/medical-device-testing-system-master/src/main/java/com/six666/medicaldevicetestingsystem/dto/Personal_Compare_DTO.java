package com.six666.medicaldevicetestingsystem.dto;

import com.six666.medicaldevicetestingsystem.entity.Project;
import com.six666.medicaldevicetestingsystem.entity.ProjectTest;
import lombok.Data;

@Data
public class Personal_Compare_DTO {
    private Project project;
    private ProjectTest projectTest;

}
