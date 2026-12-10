/*
 * Copyright (c) 2020~2021 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *    http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef POLICY_PRESET_PRODUCT_H
#define POLICY_PRESET_PRODUCT_H

#include "policy_define.h"

#define POLICY_PRODUCT 1
/* small版hiview的SysEventService（hievent_lite的hisysevent命令行工具经samgr查询/订阅）：
   samgr_server注册(ProcPutFeature->GetCommunicationStrategy)与消费方鉴权
   (IsCommunicationAllowed)均要求服务出现在策略表中，否则注册被拒(EC_PERMISSION)，
   客户端表现为hisysevent工具报"Fail to get service" */
static FeaturePolicy sysEventServiceFeaturePolicies[] = {
    {
        NULL, /* 默认feature（GetDefaultFeatureApi，feature==NULL） */
        {
            {
                .type = RANGE,
                .uidMin = 0,
                .uidMax = 9999,
            },
        },
    },
};

static PolicySetting g_productPolicies[] = {
    {
        "SysEventService",
        sysEventServiceFeaturePolicies,
        sizeof(sysEventServiceFeaturePolicies) / sizeof(FeaturePolicy),
    },
};

static int g_productPolicySize = sizeof(g_productPolicies) / sizeof(PolicySetting);

#endif // POLICY_PRESET_PRODUCT_H
