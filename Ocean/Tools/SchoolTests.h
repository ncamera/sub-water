// Included after Check in TestDive.cpp.
void SchoolTests()
{
    School school;
    Mesh rest;
    school.Draw(rest);
    std::cout<<"Live fish: "<<school.fish.size()<<" vertices: "<<rest.vertices.size()<<'\n';
    Check(school.fish.size()>=48 && rest.vertices.size()<14000,"school population and vertex budget");
    const size_t perFish=rest.vertices.size()/school.fish.size();
    const V seed=school.fish.front().life.position;
    Check(seed.x>3 && Length(seed)<5.5f,"nearby fish at startup");
    for(size_t i=0;i<school.fish.size();++i)
    {
        const auto& f=school.fish[i];
        Check(f.life.species==Species::Fish && f.life.id>=2001,"fish identity");
        for(size_t j=0;j<i;++j)
            Check(f.life.id!=school.fish[j].life.id,"unique fish ID");
    }
    Stimulus s;
    s.hero={17,-4,10.25f};
    s.wave=1;
    s.pulse=.1f;
    school.Tick(s);
    Check(!school.fish.front().seen,"sonar travels to a fish");
    s.pulse=.52f;
    school.Tick(s);
    Check(school.fish.front().seen==1 && school.fish.front().alert>.99f,"fish hears pulse");
    school.Tick(s);
    Check(school.fish.front().alert<1 && school.fish.front().alert>.9f,"reflex has memory without retrigger");
    s.hull={-14,0,0};
    for(int step=0;step<300;++step)
    {
        s.time+=1.f/60;
        s.pulse+=1.f/60;
        school.Tick(s);
        if(step==24) Check(Length(school.fish.front().life.position-seed)>.5f,"escape response");
    }
    Check(school.fish.front().alert<.01f && Length(school.fish.front().life.position-seed)<5,"regroup after reflex");

    school.fish.front().life.health=.6f;
    school.Tick(s);
    Check(school.fish.front().alert>.99f,"injury triggers a fresh escape");

    // Drive through the school at boost. Verify the swept shape including
    // oscillating tips and fins, and the unchanged index order for UE updates.
    school=School{};
    s={};
    s.hero={17,-4,10.25f};
    s.velocity=Unit(seed)*10;
    Mesh frame;
    for(int step=0;step<90;++step)
    {
        s.time+=1.f/60;
        s.hull=s.velocity*s.time;
        school.Tick(s);
        if(step%3) continue;
        frame.vertices.clear();
        frame.indices.clear();
        school.Draw(frame);
        Check(frame.indices==rest.indices && frame.vertices.size()==rest.vertices.size(),"school topology drift");
        for(size_t j=0;j<school.fish.size();++j)
        {
            const Fish& f=school.fish[j];
            const V p=f.life.position;
            Check(Length(ResolveReef(p,.86f*f.scale)-p)<.002f,"fish penetrated reef");
            Check(Length(ResolveFauna(p,.86f*f.scale,s.hero)-p)<.002f,"fish penetrated large animal");
            for(size_t k=j*perFish;k<(j+1)*perFish;++k)
            {
                const Vertex& v=frame.vertices[k];
                Check(Length(v.p-p)<f.scale*.86f && Length(v.p-s.hull)>2.35f,"fish exceeds safe envelope");
                Check(std::abs(Length(v.n)-1)<.002f,"fish vertex normal");
            }
        }
    }
    const V retired=school.fish.front().life.position;
    school.fish.front().life.state=State::Captured;
    school.fish.back().life.state=State::Dead;
    school.Tick(s);
    Mesh remaining;
    school.Draw(remaining);
    Check(Length(school.fish.front().life.position-retired)==0 &&
        remaining.vertices.size()+2*perFish==rest.vertices.size(),"removed fish stopped and hidden");
}
