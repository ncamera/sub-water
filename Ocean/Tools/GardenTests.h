void GardenTests()
{
    Garden live;
    Check(live.plants.size()>=16 && live.plants.front().life.id==1001,"orchard and first accessible seed");
    const Plant& first=live.plants.front();
    const V root=first.anchor, seed=first.life.position;
    Mesh original;
    live.Draw(original);
    Check(original.vertices.size()<17000,"garden vertex budget");
    Garden crossing=live;
    Stimulus brush;
    brush.hull={3.3f,-1.6f,-.7f};
    crossing.Tick(brush);
    Mesh bent;
    crossing.Draw(bent);
    int edges=0;
    for(size_t k=0;k<bent.indices.size();++k)
    {
        const auto& a=bent.vertices[bent.indices[k]];
        const auto& b=bent.vertices[bent.indices[k%3==2?k-2:k+1]];
        if(a.motion<2 || b.motion<2) continue;
        const V edge=b.p-a.p;
        const float t=std::clamp(Dot(brush.hull-a.p,edge)/std::max(1.e-8f,Dot(edge,edge)),0.f,1.f);
        Check(Length(a.p+edge*t-brush.hull)>1.91f,"leaf edge crosses hull");
        Check(Length(edge)<1.75f,"leaf edge stretched across hull");
        ++edges;
    }
    Check(edges>0,"deformed leaf edges exercised");
    Garden idle=live;
    Stimulus quiet;
    quiet.hull={-30,-30,0};
    Stimulus sonar=quiet;
    sonar.origin={};
    sonar.wave=1;
    for(int i=0;i<45;++i)
    {
        sonar.pulse=i/60.f;
        live.Tick(sonar);
        idle.Tick(quiet);
        if(i==5) Check(first.wave==0,"sonar waits for front");
    }
    Check(first.wave==1 && Length(first.life.position-idle.plants.front().life.position)>.12f,
        "sonar moves the seed after arrival");
    const float alarm=first.alarm;
    live.Tick(sonar);
    Check(first.alarm<alarm,"same sonar wave cannot re-trigger");
    float maxError=0;
    for(int i=-30;i<=30;++i)
    {
        Stimulus contact;
        contact.velocity={10,0,0};
        contact.hull=seed+contact.velocity*(i/60.f);
        live.Tick(contact);
        Check(Length(first.life.position-contact.hull)>2.49f,"seed pushed clear of boosted hull");
        Check(Length(first.anchor-root)<.0001f && Length(first.nodes[0].p-root)<.0001f,"pinned holdfast");
        for(int j=1;j<=Plant::Links;++j)
        {
            const float actual=Length(first.nodes[j].p-first.nodes[j-1].p);
            maxError=std::max(maxError,std::abs(actual/first.segment-1));
        }
    }
    std::cout<<"Orchard plants "<<live.plants.size()<<", vertices "<<original.vertices.size()
        <<", peak relative stretch "<<maxError<<'\n';
    Check(maxError<.18f,"bounded link stretch during contact");
    Mesh disturbed;
    live.Draw(disturbed);
    Check(disturbed.indices==original.indices,"stable dynamic topology");
    for(const Vertex& v:disturbed.vertices)
        Check(std::isfinite(Length(v.p)) && std::abs(Length(v.n)-1)<.001f,"finite deformed plant mesh");
    for(int i=0;i<300;++i)
        live.Tick(quiet);
    Check(Length(first.life.position-seed)<1.5f && first.nodes[Plant::Links].tension<.01f,
          "living seed recovers after encounter");
    for(const auto& node:first.nodes)
        Check(node.tension<.01f,"whole frond releases after contact");
    live.plants.front().life.state=State::Harvested;
    Mesh harvested;
    live.Draw(harvested);
    Check(original.vertices.size()-harvested.vertices.size()==70,"gathered seed leaves its husk");
}
