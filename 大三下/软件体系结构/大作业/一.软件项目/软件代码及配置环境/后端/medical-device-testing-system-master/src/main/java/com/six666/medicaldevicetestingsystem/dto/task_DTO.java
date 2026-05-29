package com.six666.medicaldevicetestingsystem.dto;

import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.Date;

@Data
@AllArgsConstructor
@NoArgsConstructor
public class task_DTO {
    String progress;
    String task_1;
    String task_2;
    String is_autho;
    Date auth_time;
}
